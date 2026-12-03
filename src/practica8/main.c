
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <iostring.h>
#include <HashQ.h>
#include "Libro.h"
#include "ArbolLibros.h"

#define MAX_ENTRADA 100
#define FC_MIN 30      
#define FC_MAX 60      
#define FC_REMAP 60    
#define LEN_INICIAL 5  /

typedef struct
{
	const char *nombre;
	HashQTable hash;
	unsigned int remapeos;
} Tabla;

typedef struct
{
	Tabla isbn;
	Tabla titulo;
	Tabla autor;
	Tabla fecha;
	Tabla inicialTitulo;   
	Tabla inicialAutor;    
} Motor;

#define NUM_TABLAS 6
#define TABLAS(m) { &(m)->isbn, &(m)->titulo, &(m)->autor, &(m)->fecha, &(m)->inicialTitulo, &(m)->inicialAutor }


int foldingISBN(void *dato);
int foldingTitulo(void *dato);
int foldingAutor(void *dato);
int claveFecha(void *dato);
int claveInicialTitulo(void *dato);
int claveInicialAutor(void *dato);

int compararISBN(void *a, void *b);
int compararTituloIC(void *a, void *b);
int compararAutor(void *a, void *b);
int compararFecha(void *a, void *b);
int compararInicialTitulo(void *a, void *b);
int compararInicialAutor(void *a, void *b);

int ordenTitulo(Libro *a, Libro *b);
int ordenFechaTitulo(Libro *a, Libro *b);
int ordenAutorFechaTitulo(Libro *a, Libro *b);

void crearTabla(Tabla *t, const char *nombre, fn_folding folding, fn_comparar comparar);
void agregarClave(Tabla *t, Libro *libro);
int eliminarClave(Tabla *t, Libro *libro);
size_t buscarTodos(Tabla *t, Libro *clave, ArbolLibros *resultados);
float factorCarga(Tabla *t);

void crearMotor(Motor *m, Acervo acervo);
void liberarMotor(Motor *m);
void menuTitulo(Motor *m);
void menuAutor(Motor *m);
void menuFecha(Motor *m);
void menuEliminar(Motor *m);
void buscarISBN(Motor *m);
void mostrarAcervo(Motor *m);
void mostrarTablas(Motor *m);

int leerTexto(const char *mensaje, char *buffer, size_t tam);
int leerInicial(const char *mensaje, char *inicial);
int icmp(const char *a, const char *b);


int main(void)
{
	Motor motor;
	Acervo acervo = obtener_libros();
	crearMotor(&motor, acervo);

	int opcion, corre = 1;
	while(corre)
	{
		printf("\n\n ===== MOTOR DE BUSQUEDA =====");
		printf("\n Libros en el acervo: %u", motor.isbn.hash.cant);
		printf("\n [1] Buscar por ISBN");
		printf("\n [2] Buscar por titulo");
		printf("\n [3] Buscar por autor");
		printf("\n [4] Buscar por fecha de publicacion");
		printf("\n [5] Mostrar todos los libros");
		printf("\n [6] Eliminar libro / estado de las tablas hash");
		printf("\n [0] Terminar programa");
		if(!inputEntero("\n Escoge opcion: ", &opcion))
			opcion = -1;

		switch(opcion)
		{
			case 1: buscarISBN(&motor); break;
			case 2: menuTitulo(&motor); break;
			case 3: menuAutor(&motor); break;
			case 4: menuFecha(&motor); break;
			case 5: mostrarAcervo(&motor); break;
			case 6: menuEliminar(&motor); break;
			case 0: corre = 0; break;
			default: printf("\n Opcion invalida");
		}
	}

	liberarMotor(&motor);
	printf("\n\n FIN DE PROGRAMA\n");
	return 0;
}



void crearTabla(Tabla *t, const char *nombre, fn_folding folding, fn_comparar comparar)
{
	t->nombre = nombre;
	t->remapeos = 0;
	t->hash.table = calloc(LEN_INICIAL, sizeof(void*));
	t->hash.len = LEN_INICIAL;
	t->hash.cant = 0;
	t->hash.min = FC_MIN;
	t->hash.max = FC_MAX;
	t->hash.fixed = FC_REMAP;
	t->hash.folding = folding;
	t->hash.comparar = comparar;
	t->hash.imprimir = imprimirLibro;
	t->hash.verbose = 0;
}

static void remapear(Tabla *t)
{
	unsigned int len = t->hash.len;
	remap(&t->hash);
	if(t->hash.len != len)
		t->remapeos++;
}

// Si el sondeo cuadratico no encontro lugar, se fuerza un remapeo a una tabla mas grande 
static void crecer(Tabla *t)
{
	int max = t->hash.max, fixed = t->hash.fixed;
	t->hash.max = -1;            // obliga a remap a reacomodar 
	t->hash.fixed = fixed / 2;   // el doble de tamaño
	remapear(t);
	t->hash.max = max;
	t->hash.fixed = fixed;
}

// Agregar clave + revisar factor de carga 
void agregarClave(Tabla *t, Libro *libro)
{
	while(!fn_insertKey(&t->hash, libro))
		crecer(t);
	remapear(t);
}

static int mismoLibro(void *a, void *b)
{
	return a != b;
}

// Eliminar clave (ESE libro, por direccion) + revisar factor de carga
int eliminarClave(Tabla *t, Libro *libro)
{
	fn_comparar comparar = t->hash.comparar;
	t->hash.comparar = mismoLibro;   // en tablas con claves repetidas se borra el libro exacto
	void *borrado = fn_deleteKey(&t->hash, libro);
	t->hash.comparar = comparar;
	if(borrado)
		remapear(t);
	return borrado != NULL;
}

/*
 * HashQ guarda claves repetidas (varios libros del mismo autor, anio, inicial...)
 * en la misma secuencia de sondeo. fn_searchKey solo regresa el primero, asi que
 * aqui se recorre la secuencia con fn_hashQ / fn_rehashQ hasta una casilla vacia
 * y cada coincidencia se guarda en el arbol de resultados.
 * El tamanio es primo, por lo que k = 0..len/2 da posiciones distintas.
 */
size_t buscarTodos(Tabla *t, Libro *clave, ArbolLibros *resultados)
{
	HashQTable *h = &t->hash;
	size_t n = 0;
	int indice = fn_hashQ(*h, h->folding(clave));
	for(int k = 0; k <= (int)h->len / 2; k++)
	{
		void *dato = h->table[fn_rehashQ(*h, indice, k)];
		if(!dato)
			break;
		if(dato != (void*)h && h->comparar(dato, clave) == 0)   // h = casilla borrada
		{
			n++;
			insertarArbolLibros(resultados, dato);
		}
	}
	return n;
}

float factorCarga(Tabla *t)
{
	return t->hash.len ? t->hash.cant * 100.0f / t->hash.len : 0;
}


/* =================== Construccion =================== */

void crearMotor(Motor *m, Acervo acervo)
{
	crearTabla(&m->isbn,          "ISBN",           foldingISBN,        compararISBN);
	crearTabla(&m->titulo,        "Titulo",         foldingTitulo,      compararTituloIC);
	crearTabla(&m->autor,         "Autor",          foldingAutor,       compararAutor);
	crearTabla(&m->fecha,         "Fecha",          claveFecha,         compararFecha);
	crearTabla(&m->inicialTitulo, "Inicial titulo", claveInicialTitulo, compararInicialTitulo);
	crearTabla(&m->inicialAutor,  "Inicial autor",  claveInicialAutor,  compararInicialAutor);

	Tabla *tablas[NUM_TABLAS] = TABLAS(m);
	for(size_t i = 0; i < acervo.cantidad; i++)
		for(int t = 0; t < NUM_TABLAS; t++)
			agregarClave(tablas[t], &acervo.libros[i]);
}

void liberarMotor(Motor *m)
{
	Tabla *tablas[NUM_TABLAS] = TABLAS(m);
	for(int t = 0; t < NUM_TABLAS; t++)
	{
		free(tablas[t]->hash.table);
		tablas[t]->hash.table = NULL;
	}
}


/* =================== Busquedas =================== */

void buscarISBN(Motor *m)
{
	Libro clave = {0};
	if(!leerTexto("\n ISBN: ", clave.isbn, sizeof(clave.isbn)))
		return;
	Libro *libro = fn_searchKey(&m->isbn.hash, &clave);
	if(libro)
	{
		printf("\n LIBRO ENCONTRADO:\n ");
		imprimirLibro(libro);
	}
	else
		printf("\n No existe un libro con ISBN %s", clave.isbn);
}


void menuTitulo(Motor *m)
{
	int opcion;
	printf("\n --- Buscar por titulo ---");
	printf("\n [1] Por titulo");
	printf("\n [2] Por rango de iniciales");
	if(!inputEntero("\n Escoge opcion: ", &opcion))
		return;

	ArbolLibros resultados = crearArbolLibros(ordenTitulo);
	Libro clave = {0};

	if(opcion == 1)
	{
		if(!leerTexto("\n Titulo: ", clave.titulo, sizeof(clave.titulo)))
			return;
		Libro *libro = fn_searchKey(&m->titulo.hash, &clave);
		if(libro)
			insertarArbolLibros(&resultados, libro);
	}
	else if(opcion == 2)
	{
		char inf, sup;
		if(!leerInicial("\n Inicial inferior: ", &inf) || !leerInicial(" Inicial superior: ", &sup))
			return;
		if(inf > sup) { char aux = inf; inf = sup; sup = aux; }
		printf("\n Titulos de la '%c' a la '%c', ordenados por titulo:", inf, sup);
		for(int c = inf; c <= sup; c++)
		{
			clave.titulo[0] = (char)c;
			buscarTodos(&m->inicialTitulo, &clave, &resultados);
		}
	}
	else
	{
		printf("\n Opcion invalida");
		return;
	}
	imprimirArbolLibros(&resultados);
	liberarArbolLibros(&resultados);
}


void menuAutor(Motor *m)
{
	int opcion;
	printf("\n --- Buscar por autor ---");
	printf("\n [1] Por nombre del autor");
	printf("\n [2] Por rango de iniciales");
	if(!inputEntero("\n Escoge opcion: ", &opcion))
		return;

	ArbolLibros resultados;
	Libro clave = {0};

	if(opcion == 1)
	{
		if(!leerTexto("\n Autor: ", clave.autor, sizeof(clave.autor)))
			return;
		resultados = crearArbolLibros(ordenFechaTitulo);
		printf("\n Libros de %s, ordenados por fecha:", clave.autor);
		buscarTodos(&m->autor, &clave, &resultados);
	}
	else if(opcion == 2)
	{
		char inf, sup;
		if(!leerInicial("\n Inicial inferior: ", &inf) || !leerInicial(" Inicial superior: ", &sup))
			return;
		if(inf > sup) { char aux = inf; inf = sup; sup = aux; }
		resultados = crearArbolLibros(ordenAutorFechaTitulo);
		printf("\n Autores de la '%c' a la '%c', ordenados por autor:", inf, sup);
		for(int c = inf; c <= sup; c++)
		{
			clave.autor[0] = (char)c;
			buscarTodos(&m->inicialAutor, &clave, &resultados);
		}
	}
	else
	{
		printf("\n Opcion invalida");
		return;
	}
	imprimirArbolLibros(&resultados);
	liberarArbolLibros(&resultados);
}


void menuFecha(Motor *m)
{
	int opcion;
	printf("\n --- Buscar por fecha de publicacion ---");
	printf("\n [1] Por anio");
	printf("\n [2] Por rango de anios");
	if(!inputEntero("\n Escoge opcion: ", &opcion))
		return;

	ArbolLibros resultados;
	Libro clave = {0};

	if(opcion == 1)
	{
		if(!inputEntero("\n Anio: ", &clave.fecha))
		{
			printf("\n Anio invalido");
			return;
		}
		resultados = crearArbolLibros(ordenTitulo);
		printf("\n Libros publicados en %d, ordenados por titulo:", clave.fecha);
		buscarTodos(&m->fecha, &clave, &resultados);
	}
	else if(opcion == 2)
	{
		int inf, sup;
		if(!inputEntero("\n Anio inferior: ", &inf) || !inputEntero(" Anio superior: ", &sup))
		{
			printf("\n Anio invalido");
			return;
		}
		if(inf > sup) { int aux = inf; inf = sup; sup = aux; }
		resultados = crearArbolLibros(ordenFechaTitulo);
		printf("\n Libros de %d a %d, ordenados por fecha y titulo:", inf, sup);
		for(int anio = inf; anio <= sup; anio++)
		{
			clave.fecha = anio;
			buscarTodos(&m->fecha, &clave, &resultados);
		}
	}
	else
	{
		printf("\n Opcion invalida");
		return;
	}
	imprimirArbolLibros(&resultados);
	liberarArbolLibros(&resultados);
}


void mostrarAcervo(Motor *m)
{
	HashQTable *h = &m->isbn.hash;
	ArbolLibros todos = crearArbolLibros(ordenTitulo);
	for(unsigned int i = 0; i < h->len; i++)
		if(h->table[i] && h->table[i] != (void*)h)
			insertarArbolLibros(&todos, h->table[i]);
	printf("\n Acervo completo, ordenado por titulo:");
	imprimirArbolLibros(&todos);
	liberarArbolLibros(&todos);
}


/* =================== Submenu de eliminacion =================== */

void menuEliminar(Motor *m)
{
	int opcion = -1;
	while(opcion != 0)
	{
		printf("\n\n --- Administracion del acervo ---");
		printf("\n [1] Eliminar libro por ISBN");
		printf("\n [2] Mostrar estado de las tablas hash");
		printf("\n [0] Regresar");
		if(!inputEntero("\n Escoge opcion: ", &opcion))
			opcion = -1;

		if(opcion == 1)
		{
			Libro clave = {0};
			if(!leerTexto("\n ISBN del libro a eliminar: ", clave.isbn, sizeof(clave.isbn)))
				continue;
			Libro *libro = fn_searchKey(&m->isbn.hash, &clave);
			if(!libro)
			{
				printf("\n No existe un libro con ISBN %s", clave.isbn);
				continue;
			}
			printf("\n ");
			imprimirLibro(libro);
			char resp[MAX_ENTRADA];
			if(!leerTexto("\n Eliminar este libro? (s/n): ", resp, sizeof(resp)) || tolower((unsigned char)resp[0]) != 's')
			{
				printf("\n Cancelado");
				continue;
			}
			/* Se elimina de TODAS las tablas hash */
			Tabla *tablas[NUM_TABLAS] = TABLAS(m);
			for(int t = 0; t < NUM_TABLAS; t++)
				eliminarClave(tablas[t], libro);
			printf("\n Libro eliminado de las %d tablas hash", NUM_TABLAS);
			mostrarTablas(m);
		}
		else if(opcion == 2)
			mostrarTablas(m);
		else if(opcion != 0)
			printf("\n Opcion invalida");
	}
}

void mostrarTablas(Motor *m)
{
	Tabla *tablas[NUM_TABLAS] = TABLAS(m);
	printf("\n\n %-16s %8s %8s %10s %9s", "TABLA", "CLAVES", "TAMANIO", "F. CARGA", "REMAPEOS");
	for(int t = 0; t < NUM_TABLAS; t++)
		printf("\n %-16s %8u %8u %9.2f%% %9u", tablas[t]->nombre,
			tablas[t]->hash.cant, tablas[t]->hash.len, factorCarga(tablas[t]), tablas[t]->remapeos);
}


/* =================== Folding =================== */

/*
 * ISBN - folding por desplazamiento (shift folding):
 * se toman solo los digitos y se parten en bloques de 3 que se suman.
 *   978-3-16-148410-0  ->  978 + 316 + 148 + 410 + 0 = 1852
 * Los guiones no importan: "9783161484100" genera la misma clave.
 */
int foldingISBN(void *dato)
{
	unsigned int suma = 0, bloque = 0;
	int digitos = 0;
	for(const char *c = ((Libro*)dato)->isbn; *c; c++)
	{
		int d;
		if(isdigit((unsigned char)*c))
			d = *c - '0';
		else if(toupper((unsigned char)*c) == 'X')  /* digito verificador 10 */
			d = 10;
		else
			continue;
		bloque = bloque * 10 + d;
		if(++digitos == 3)
		{
			suma += bloque;
			bloque = 0;
			digitos = 0;
		}
	}
	return (int)((suma + bloque) & 0x7FFFFFFF);
}

/*
 * Titulo - folding por desplazamiento ponderado:
 * el titulo (en minusculas) se parte en bloques de 3 caracteres; cada bloque
 * forma un numero (c0*256^2 + c1*256 + c2) y se suma multiplicado por su posicion.
 *   "el quijote" -> ("el ")*1 + ("qui")*2 + ("jot")*3 + ("e")*4
 */
int foldingTitulo(void *dato)
{
	unsigned int clave = 0, bloque = 0, sector = 1;
	int n = 0;
	for(const char *c = ((Libro*)dato)->titulo; *c; c++)
	{
		bloque = bloque * 256 + (unsigned char)tolower((unsigned char)*c);
		if(++n == 3)
		{
			clave += bloque * sector++;
			bloque = 0;
			n = 0;
		}
	}
	return (int)((clave + bloque * sector) & 0x7FFFFFFF);
}

/*
 * Autor - folding por limites (boundary folding):
 * el nombre (en minusculas) se parte en bloques de 3 caracteres y los bloques
 * en posicion impar se invierten antes de sumarse ("abc" -> "cba"), asi
 * nombres con letras parecidas generan claves mas distintas.
 *   "dan brown" -> ("dan") + ("rb ")invertido + ("own")
 */
int foldingAutor(void *dato)
{
	unsigned int clave = 0;
	const char *s = ((Libro*)dato)->autor;
	size_t len = strlen(s);
	for(size_t i = 0, sector = 0; i < len; i += 3, sector++)
	{
		unsigned int bloque = 0;
		size_t fin = (i + 3 < len) ? i + 3 : len;
		if(sector % 2 == 0)
			for(size_t j = i; j < fin; j++)
				bloque = bloque * 256 + (unsigned char)tolower((unsigned char)s[j]);
		else
			for(size_t j = fin; j-- > i; )
				bloque = bloque * 256 + (unsigned char)tolower((unsigned char)s[j]);
		clave += bloque;
	}
	return (int)(clave & 0x7FFFFFFF);
}

/* Fecha: el anio ya es numerico, se usa directo (metodo de division) */
int claveFecha(void *dato)
{
	return ((Libro*)dato)->fecha & 0x7FFFFFFF;
}

/* Iniciales: el codigo de la primera letra en mayuscula */
int claveInicialTitulo(void *dato)
{
	return toupper((unsigned char)((Libro*)dato)->titulo[0]);
}

int claveInicialAutor(void *dato)
{
	return toupper((unsigned char)((Libro*)dato)->autor[0]);
}


/* =================== Comparacion de claves (0 = iguales) =================== */

/* Compara solo digitos (y X), ignorando guiones y espacios */
int compararISBN(void *va, void *vb)
{
	const char *p = ((Libro*)va)->isbn, *q = ((Libro*)vb)->isbn;
	while(1)
	{
		while(*p && !isalnum((unsigned char)*p)) p++;
		while(*q && !isalnum((unsigned char)*q)) q++;
		if(!*p || !*q)
			return !(!*p && !*q);
		if(toupper((unsigned char)*p) != toupper((unsigned char)*q))
			return 1;
		p++;
		q++;
	}
}

int compararTituloIC(void *a, void *b)      { return icmp(((Libro*)a)->titulo, ((Libro*)b)->titulo); }
int compararAutor(void *a, void *b)         { return icmp(((Libro*)a)->autor, ((Libro*)b)->autor); }
int compararFecha(void *a, void *b)         { return ((Libro*)a)->fecha != ((Libro*)b)->fecha; }
int compararInicialTitulo(void *a, void *b) { return claveInicialTitulo(a) != claveInicialTitulo(b); }
int compararInicialAutor(void *a, void *b)  { return claveInicialAutor(a) != claveInicialAutor(b); }


/* =================== Orden de resultados =================== */

int ordenTitulo(Libro *a, Libro *b)
{
	int r = icmp(a->titulo, b->titulo);
	return r ? r : strcmp(a->isbn, b->isbn);
}

int ordenFechaTitulo(Libro *a, Libro *b)
{
	if(a->fecha != b->fecha)
		return a->fecha < b->fecha ? -1 : 1;
	return ordenTitulo(a, b);
}

int ordenAutorFechaTitulo(Libro *a, Libro *b)
{
	int r = icmp(a->autor, b->autor);
	return r ? r : ordenFechaTitulo(a, b);
}


/* =================== Utilidades =================== */

/* Comparacion sin distinguir mayusculas */
int icmp(const char *a, const char *b)
{
	for(; *a && *b; a++, b++)
	{
		int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
		if(x != y)
			return x < y ? -1 : 1;
	}
	return (unsigned char)*a - (unsigned char)*b;
}

/* Lee una cadena, quita espacios de los extremos y la copia en buffer (max tam-1) */
int leerTexto(const char *mensaje, char *buffer, size_t tam)
{
	char entrada[MAX_ENTRADA];
	if(!inputCadena((char*)mensaje, entrada, MAX_ENTRADA))
		return 0;
	char *ini = entrada;
	while(isspace((unsigned char)*ini)) ini++;
	size_t len = strlen(ini);
	while(len && isspace((unsigned char)ini[len - 1])) ini[--len] = '\0';
	if(!len)
	{
		printf("\n No escribiste nada");
		return 0;
	}
	strncpy(buffer, ini, tam - 1);
	buffer[tam - 1] = '\0';
	return 1;
}

int leerInicial(const char *mensaje, char *inicial)
{
	char entrada[MAX_ENTRADA];
	if(!leerTexto(mensaje, entrada, sizeof(entrada)))
		return 0;
	if(!isalnum((unsigned char)entrada[0]))
	{
		printf("\n Escribe una letra o un numero");
		return 0;
	}
	*inicial = (char)toupper((unsigned char)entrada[0]);
	return 1;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <iostring.h>
#include <HashQ.h>
#include "Libro.h"
#include "ArbolLibros.h"

#define MAX_ENTRADA 100
#define FC_MIN 30      /* factor de carga minim) *o (%/
#define FC_MAX 60      /* factor de carga maximo (%) */
#define FC_REMAP 60    /* al remapear las claves quedan en el 60% */
#define LEN_INICIAL 5  /* primo */

/* Tabla hash (HashQ) + datos para mostrar su estado */
typedef struct
{
	const char *nombre;
	HashQTable hash;
	unsigned int remapeos;
} Tabla;

/* Una tabla hash por cada clave de busqueda */
typedef struct
{
	Tabla isbn;
	Tabla titulo;
	Tabla autor;
	Tabla fecha;
	Tabla inicialTitulo;   /* para busqueda en rango de iniciales del titulo */
	Tabla inicialAutor;    /* para busqueda en rango de iniciales del autor  */
} Motor;

#define NUM_TABLAS 6
#define TABLAS(m) { &(m)->isbn, &(m)->titulo, &(m)->autor, &(m)->fecha, &(m)->inicialTitulo, &(m)->inicialAutor }


/* ---------- Funciones folding (generacion de claves) ---------- */
int foldingISBN(void *dato);
int foldingTitulo(void *dato);
int foldingAutor(void *dato);
int claveFecha(void *dato);
int claveInicialTitulo(void *dato);
int claveInicialAutor(void *dato);

/* ---------- Comparacion de claves para HashQ (0 = misma clave) ---------- */
int compararISBN(void *a, void *b);
int compararTituloIC(void *a, void *b);
int compararAutor(void *a, void *b);
int compararFecha(void *a, void *b);
int compararInicialTitulo(void *a, void *b);
int compararInicialAutor(void *a, void *b);

/* ---------- Orden de los resultados en el arbol ---------- */
int ordenTitulo(Libro *a, Libro *b);
int ordenFechaTitulo(Libro *a, Libro *b);
int ordenAutorFechaTitulo(Libro *a, Libro *b);

/* ---------- Operaciones sobre las tablas HashQ ---------- */
void crearTabla(Tabla *t, const char *nombre, fn_folding folding, fn_comparar comparar);
void agregarClave(Tabla *t, Libro *libro);
int eliminarClave(Tabla *t, Libro *libro);
size_t buscarTodos(Tabla *t, Libro *clave, ArbolLibros *resultados);
float factorCarga(Tabla *t);

void crearMotor(Motor *m, Acervo acervo);
void liberarMotor(Motor *m);
void menuTitulo(Motor *m);
void menuAutor(Motor *m);
void menuFecha(Motor *m);
void menuEliminar(Motor *m);
void buscarISBN(Motor *m);
void mostrarAcervo(Motor *m);
void mostrarTablas(Motor *m);

int leerTexto(const char *mensaje, char *buffer, size_t tam);
int leerInicial(const char *mensaje, char *inicial);
int icmp(const char *a, const char *b);


int main(void)
{
	Motor motor;
	Acervo acervo = obtener_libros();
	crearMotor(&motor, acervo);

	int opcion, corre = 1;
	while(corre)
	{
		printf("\n\n ===== MOTOR DE BUSQUEDA =====");
		printf("\n Libros en el acervo: %u", motor.isbn.hash.cant);
		printf("\n [1] Buscar por ISBN");
		printf("\n [2] Buscar por titulo");
		printf("\n [3] Buscar por autor");
		printf("\n [4] Buscar por fecha de publicacion");
		printf("\n [5] Mostrar todos los libros");
		printf("\n [6] Eliminar libro / estado de las tablas hash");
		printf("\n [0] Terminar programa");
		if(!inputEntero("\n Escoge opcion: ", &opcion))
			opcion = -1;

		switch(opcion)
		{
			case 1: buscarISBN(&motor); break;
			case 2: menuTitulo(&motor); break;
			case 3: menuAutor(&motor); break;
			case 4: menuFecha(&motor); break;
			case 5: mostrarAcervo(&motor); break;
			case 6: menuEliminar(&motor); break;
			case 0: corre = 0; break;
			default: printf("\n Opcion invalida");
		}
	}

	liberarMotor(&motor);
	printf("\n\n FIN DE PROGRAMA\n");
	return 0;
}


/* =================== Tablas HashQ =================== */

void crearTabla(Tabla *t, const char *nombre, fn_folding folding, fn_comparar comparar)
{
	t->nombre = nombre;
	t->remapeos = 0;
	t->hash.table = calloc(LEN_INICIAL, sizeof(void*));
	t->hash.len = LEN_INICIAL;
	t->hash.cant = 0;
	t->hash.min = FC_MIN;
	t->hash.max = FC_MAX;
	t->hash.fixed = FC_REMAP;
	t->hash.folding = folding;
	t->hash.comparar = comparar;
	t->hash.imprimir = imprimirLibro;
	t->hash.verbose = 0;
}

/* remap de HashQ: solo reacomoda si el factor esta fuera de 30%-60% */
static void remapear(Tabla *t)
{
	unsigned int len = t->hash.len;
	remap(&t->hash);
	if(t->hash.len != len)
		t->remapeos++;
}

/* Si el sondeo cuadratico no encontro lugar, se fuerza un remapeo a una tabla mas grande */
static void crecer(Tabla *t)
{
	int max = t->hash.max, fixed = t->hash.fixed;
	t->hash.max = -1;            /* obliga a remap a reacomodar */
	t->hash.fixed = fixed / 2;   /* ~el doble de tamanio */
	remapear(t);
	t->hash.max = max;
	t->hash.fixed = fixed;
}

/* Agregar clave + revisar factor de carga */
void agregarClave(Tabla *t, Libro *libro)
{
	while(!fn_insertKey(&t->hash, libro))
		crecer(t);
	remapear(t);
}

static int mismoLibro(void *a, void *b)
{
	return a != b;
}

/* Eliminar clave (ESE libro, por direccion) + revisar factor de carga */
int eliminarClave(Tabla *t, Libro *libro)
{
	fn_comparar comparar = t->hash.comparar;
	t->hash.comparar = mismoLibro;   /* en tablas con claves repetidas se borra el libro exacto */
	void *borrado = fn_deleteKey(&t->hash, libro);
	t->hash.comparar = comparar;
	if(borrado)
		remapear(t);
	return borrado != NULL;
}

/*
 * HashQ guarda claves repetidas (varios libros del mismo autor, anio, inicial...)
 * en la misma secuencia de sondeo. fn_searchKey solo regresa el primero, asi que
 * aqui se recorre la secuencia con fn_hashQ / fn_rehashQ hasta una casilla vacia
 * y cada coincidencia se guarda en el arbol de resultados.
 * El tamanio es primo, por lo que k = 0..len/2 da posiciones distintas.
 */
size_t buscarTodos(Tabla *t, Libro *clave, ArbolLibros *resultados)
{
	HashQTable *h = &t->hash;
	size_t n = 0;
	int indice = fn_hashQ(*h, h->folding(clave));
	for(int k = 0; k <= (int)h->len / 2; k++)
	{
		void *dato = h->table[fn_rehashQ(*h, indice, k)];
		if(!dato)
			break;
		if(dato != (void*)h && h->comparar(dato, clave) == 0)   /* h = casilla borrada */
		{
			n++;
			insertarArbolLibros(resultados, dato);
		}
	}
	return n;
}

float factorCarga(Tabla *t)
{
	return t->hash.len ? t->hash.cant * 100.0f / t->hash.len : 0;
}


/* =================== Construccion =================== */

void crearMotor(Motor *m, Acervo acervo)
{
	crearTabla(&m->isbn,          "ISBN",           foldingISBN,        compararISBN);
	crearTabla(&m->titulo,        "Titulo",         foldingTitulo,      compararTituloIC);
	crearTabla(&m->autor,         "Autor",          foldingAutor,       compararAutor);
	crearTabla(&m->fecha,         "Fecha",          claveFecha,         compararFecha);
	crearTabla(&m->inicialTitulo, "Inicial titulo", claveInicialTitulo, compararInicialTitulo);
	crearTabla(&m->inicialAutor,  "Inicial autor",  claveInicialAutor,  compararInicialAutor);

	Tabla *tablas[NUM_TABLAS] = TABLAS(m);
	for(size_t i = 0; i < acervo.cantidad; i++)
		for(int t = 0; t < NUM_TABLAS; t++)
			agregarClave(tablas[t], &acervo.libros[i]);
}

void liberarMotor(Motor *m)
{
	Tabla *tablas[NUM_TABLAS] = TABLAS(m);
	for(int t = 0; t < NUM_TABLAS; t++)
	{
		free(tablas[t]->hash.table);
		tablas[t]->hash.table = NULL;
	}
}


/* =================== Busquedas =================== */

void buscarISBN(Motor *m)
{
	Libro clave = {0};
	if(!leerTexto("\n ISBN: ", clave.isbn, sizeof(clave.isbn)))
		return;
	Libro *libro = fn_searchKey(&m->isbn.hash, &clave);
	if(libro)
	{
		printf("\n LIBRO ENCONTRADO:\n ");
		imprimirLibro(libro);
	}
	else
		printf("\n No existe un libro con ISBN %s", clave.isbn);
}


void menuTitulo(Motor *m)
{
	int opcion;
	printf("\n --- Buscar por titulo ---");
	printf("\n [1] Por titulo");
	printf("\n [2] Por rango de iniciales");
	if(!inputEntero("\n Escoge opcion: ", &opcion))
		return;

	ArbolLibros resultados = crearArbolLibros(ordenTitulo);
	Libro clave = {0};

	if(opcion == 1)
	{
		if(!leerTexto("\n Titulo: ", clave.titulo, sizeof(clave.titulo)))
			return;
		Libro *libro = fn_searchKey(&m->titulo.hash, &clave);
		if(libro)
			insertarArbolLibros(&resultados, libro);
	}
	else if(opcion == 2)
	{
		char inf, sup;
		if(!leerInicial("\n Inicial inferior: ", &inf) || !leerInicial(" Inicial superior: ", &sup))
			return;
		if(inf > sup) { char aux = inf; inf = sup; sup = aux; }
		printf("\n Titulos de la '%c' a la '%c', ordenados por titulo:", inf, sup);
		for(int c = inf; c <= sup; c++)
		{
			clave.titulo[0] = (char)c;
			buscarTodos(&m->inicialTitulo, &clave, &resultados);
		}
	}
	else
	{
		printf("\n Opcion invalida");
		return;
	}
	imprimirArbolLibros(&resultados);
	liberarArbolLibros(&resultados);
}


void menuAutor(Motor *m)
{
	int opcion;
	printf("\n --- Buscar por autor ---");
	printf("\n [1] Por nombre del autor");
	printf("\n [2] Por rango de iniciales");
	if(!inputEntero("\n Escoge opcion: ", &opcion))
		return;

	ArbolLibros resultados;
	Libro clave = {0};

	if(opcion == 1)
	{
		if(!leerTexto("\n Autor: ", clave.autor, sizeof(clave.autor)))
			return;
		resultados = crearArbolLibros(ordenFechaTitulo);
		printf("\n Libros de %s, ordenados por fecha:", clave.autor);
		buscarTodos(&m->autor, &clave, &resultados);
	}
	else if(opcion == 2)
	{
		char inf, sup;
		if(!leerInicial("\n Inicial inferior: ", &inf) || !leerInicial(" Inicial superior: ", &sup))
			return;
		if(inf > sup) { char aux = inf; inf = sup; sup = aux; }
		resultados = crearArbolLibros(ordenAutorFechaTitulo);
		printf("\n Autores de la '%c' a la '%c', ordenados por autor:", inf, sup);
		for(int c = inf; c <= sup; c++)
		{
			clave.autor[0] = (char)c;
			buscarTodos(&m->inicialAutor, &clave, &resultados);
		}
	}
	else
	{
		printf("\n Opcion invalida");
		return;
	}
	imprimirArbolLibros(&resultados);
	liberarArbolLibros(&resultados);
}


void menuFecha(Motor *m)
{
	int opcion;
	printf("\n --- Buscar por fecha de publicacion ---");
	printf("\n [1] Por anio");
	printf("\n [2] Por rango de anios");
	if(!inputEntero("\n Escoge opcion: ", &opcion))
		return;

	ArbolLibros resultados;
	Libro clave = {0};

	if(opcion == 1)
	{
		if(!inputEntero("\n Anio: ", &clave.fecha))
		{
			printf("\n Anio invalido");
			return;
		}
		resultados = crearArbolLibros(ordenTitulo);
		printf("\n Libros publicados en %d, ordenados por titulo:", clave.fecha);
		buscarTodos(&m->fecha, &clave, &resultados);
	}
	else if(opcion == 2)
	{
		int inf, sup;
		if(!inputEntero("\n Anio inferior: ", &inf) || !inputEntero(" Anio superior: ", &sup))
		{
			printf("\n Anio invalido");
			return;
		}
		if(inf > sup) { int aux = inf; inf = sup; sup = aux; }
		resultados = crearArbolLibros(ordenFechaTitulo);
		printf("\n Libros de %d a %d, ordenados por fecha y titulo:", inf, sup);
		for(int anio = inf; anio <= sup; anio++)
		{
			clave.fecha = anio;
			buscarTodos(&m->fecha, &clave, &resultados);
		}
	}
	else
	{
		printf("\n Opcion invalida");
		return;
	}
	imprimirArbolLibros(&resultados);
	liberarArbolLibros(&resultados);
}


void mostrarAcervo(Motor *m)
{
	HashQTable *h = &m->isbn.hash;
	ArbolLibros todos = crearArbolLibros(ordenTitulo);
	for(unsigned int i = 0; i < h->len; i++)
		if(h->table[i] && h->table[i] != (void*)h)
			insertarArbolLibros(&todos, h->table[i]);
	printf("\n Acervo completo, ordenado por titulo:");
	imprimirArbolLibros(&todos);
	liberarArbolLibros(&todos);
}


/* =================== Submenu de eliminacion =================== */

void menuEliminar(Motor *m)
{
	int opcion = -1;
	while(opcion != 0)
	{
		printf("\n\n --- Administracion del acervo ---");
		printf("\n [1] Eliminar libro por ISBN");
		printf("\n [2] Mostrar estado de las tablas hash");
		printf("\n [0] Regresar");
		if(!inputEntero("\n Escoge opcion: ", &opcion))
			opcion = -1;

		if(opcion == 1)
		{
			Libro clave = {0};
			if(!leerTexto("\n ISBN del libro a eliminar: ", clave.isbn, sizeof(clave.isbn)))
				continue;
			Libro *libro = fn_searchKey(&m->isbn.hash, &clave);
			if(!libro)
			{
				printf("\n No existe un libro con ISBN %s", clave.isbn);
				continue;
			}
			printf("\n ");
			imprimirLibro(libro);
			char resp[MAX_ENTRADA];
			if(!leerTexto("\n Eliminar este libro? (s/n): ", resp, sizeof(resp)) || tolower((unsigned char)resp[0]) != 's')
			{
				printf("\n Cancelado");
				continue;
			}
			/* Se elimina de TODAS las tablas hash */
			Tabla *tablas[NUM_TABLAS] = TABLAS(m);
			for(int t = 0; t < NUM_TABLAS; t++)
				eliminarClave(tablas[t], libro);
			printf("\n Libro eliminado de las %d tablas hash", NUM_TABLAS);
			mostrarTablas(m);
		}
		else if(opcion == 2)
			mostrarTablas(m);
		else if(opcion != 0)
			printf("\n Opcion invalida");
	}
}

void mostrarTablas(Motor *m)
{
	Tabla *tablas[NUM_TABLAS] = TABLAS(m);
	printf("\n\n %-16s %8s %8s %10s %9s", "TABLA", "CLAVES", "TAMANIO", "F. CARGA", "REMAPEOS");
	for(int t = 0; t < NUM_TABLAS; t++)
		printf("\n %-16s %8u %8u %9.2f%% %9u", tablas[t]->nombre,
			tablas[t]->hash.cant, tablas[t]->hash.len, factorCarga(tablas[t]), tablas[t]->remapeos);
}


/* =================== Folding =================== */

/*
 * ISBN - folding por desplazamiento (shift folding):
 * se toman solo los digitos y se parten en bloques de 3 que se suman.
 *   978-3-16-148410-0  ->  978 + 316 + 148 + 410 + 0 = 1852
 * Los guiones no importan: "9783161484100" genera la misma clave.
 */
int foldingISBN(void *dato)
{
	unsigned int suma = 0, bloque = 0;
	int digitos = 0;
	for(const char *c = ((Libro*)dato)->isbn; *c; c++)
	{
		int d;
		if(isdigit((unsigned char)*c))
			d = *c - '0';
		else if(toupper((unsigned char)*c) == 'X')  /* digito verificador 10 */
			d = 10;
		else
			continue;
		bloque = bloque * 10 + d;
		if(++digitos == 3)
		{
			suma += bloque;
			bloque = 0;
			digitos = 0;
		}
	}
	return (int)((suma + bloque) & 0x7FFFFFFF);
}

/*
 * Titulo - folding por desplazamiento ponderado:
 * el titulo (en minusculas) se parte en bloques de 3 caracteres; cada bloque
 * forma un numero (c0*256^2 + c1*256 + c2) y se suma multiplicado por su posicion.
 *   "el quijote" -> ("el ")*1 + ("qui")*2 + ("jot")*3 + ("e")*4
 */
int foldingTitulo(void *dato)
{
	unsigned int clave = 0, bloque = 0, sector = 1;
	int n = 0;
	for(const char *c = ((Libro*)dato)->titulo; *c; c++)
	{
		bloque = bloque * 256 + (unsigned char)tolower((unsigned char)*c);
		if(++n == 3)
		{
			clave += bloque * sector++;
			bloque = 0;
			n = 0;
		}
	}
	return (int)((clave + bloque * sector) & 0x7FFFFFFF);
}

/*
 * Autor - folding por limites (boundary folding):
 * el nombre (en minusculas) se parte en bloques de 3 caracteres y los bloques
 * en posicion impar se invierten antes de sumarse ("abc" -> "cba"), asi
 * nombres con letras parecidas generan claves mas distintas.
 *   "dan brown" -> ("dan") + ("rb ")invertido + ("own")
 */
int foldingAutor(void *dato)
{
	unsigned int clave = 0;
	const char *s = ((Libro*)dato)->autor;
	size_t len = strlen(s);
	for(size_t i = 0, sector = 0; i < len; i += 3, sector++)
	{
		unsigned int bloque = 0;
		size_t fin = (i + 3 < len) ? i + 3 : len;
		if(sector % 2 == 0)
			for(size_t j = i; j < fin; j++)
				bloque = bloque * 256 + (unsigned char)tolower((unsigned char)s[j]);
		else
			for(size_t j = fin; j-- > i; )
				bloque = bloque * 256 + (unsigned char)tolower((unsigned char)s[j]);
		clave += bloque;
	}
	return (int)(clave & 0x7FFFFFFF);
}

/* Fecha: el anio ya es numerico, se usa directo (metodo de division) */
int claveFecha(void *dato)
{
	return ((Libro*)dato)->fecha & 0x7FFFFFFF;
}

/* Iniciales: el codigo de la primera letra en mayuscula */
int claveInicialTitulo(void *dato)
{
	return toupper((unsigned char)((Libro*)dato)->titulo[0]);
}

int claveInicialAutor(void *dato)
{
	return toupper((unsigned char)((Libro*)dato)->autor[0]);
}


/* =================== Comparacion de claves (0 = iguales) =================== */

/* Compara solo digitos (y X), ignorando guiones y espacios */
int compararISBN(void *va, void *vb)
{
	const char *p = ((Libro*)va)->isbn, *q = ((Libro*)vb)->isbn;
	while(1)
	{
		while(*p && !isalnum((unsigned char)*p)) p++;
		while(*q && !isalnum((unsigned char)*q)) q++;
		if(!*p || !*q)
			return !(!*p && !*q);
		if(toupper((unsigned char)*p) != toupper((unsigned char)*q))
			return 1;
		p++;
		q++;
	}
}

int compararTituloIC(void *a, void *b)      { return icmp(((Libro*)a)->titulo, ((Libro*)b)->titulo); }
int compararAutor(void *a, void *b)         { return icmp(((Libro*)a)->autor, ((Libro*)b)->autor); }
int compararFecha(void *a, void *b)         { return ((Libro*)a)->fecha != ((Libro*)b)->fecha; }
int compararInicialTitulo(void *a, void *b) { return claveInicialTitulo(a) != claveInicialTitulo(b); }
int compararInicialAutor(void *a, void *b)  { return claveInicialAutor(a) != claveInicialAutor(b); }


/* =================== Orden de resultados =================== */

int ordenTitulo(Libro *a, Libro *b)
{
	int r = icmp(a->titulo, b->titulo);
	return r ? r : strcmp(a->isbn, b->isbn);
}

int ordenFechaTitulo(Libro *a, Libro *b)
{
	if(a->fecha != b->fecha)
		return a->fecha < b->fecha ? -1 : 1;
	return ordenTitulo(a, b);
}

int ordenAutorFechaTitulo(Libro *a, Libro *b)
{
	int r = icmp(a->autor, b->autor);
	return r ? r : ordenFechaTitulo(a, b);
}


/* =================== Utilidades =================== */

/* Comparacion sin distinguir mayusculas */
int icmp(const char *a, const char *b)
{
	for(; *a && *b; a++, b++)
	{
		int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
		if(x != y)
			return x < y ? -1 : 1;
	}
	return (unsigned char)*a - (unsigned char)*b;
}

/* Lee una cadena, quita espacios de los extremos y la copia en buffer (max tam-1) */
int leerTexto(const char *mensaje, char *buffer, size_t tam)
{
	char entrada[MAX_ENTRADA];
	if(!inputCadena((char*)mensaje, entrada, MAX_ENTRADA))
		return 0;
	char *ini = entrada;
	while(isspace((unsigned char)*ini)) ini++;
	size_t len = strlen(ini);
	while(len && isspace((unsigned char)ini[len - 1])) ini[--len] = '\0';
	if(!len)
	{
		printf("\n No escribiste nada");
		return 0;
	}
	strncpy(buffer, ini, tam - 1);
	buffer[tam - 1] = '\0';
	return 1;
}

int leerInicial(const char *mensaje, char *inicial)
{
	char entrada[MAX_ENTRADA];
	if(!leerTexto(mensaje, entrada, sizeof(entrada)))
		return 0;
	if(!isalnum((unsigned char)entrada[0]))
	{
		printf("\n Escribe una letra o un numero");
		return 0;
	}
	*inicial = (char)toupper((unsigned char)entrada[0]);
	return 1;
}
