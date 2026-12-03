#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <iostring.h>
#include <Nodo.h>
#include <arbol.h>

#define PRIORIDAD_MIN -1   
#define PRIORIDAD_MAX  1   
#define MAX_NOMBRE 40
#define VISTA_PREVIA 5

typedef struct
{
	char nombre[MAX_NOMBRE];
	int paginas;
} Archivo;


typedef struct
{
	Archivo **datos;
	size_t cant;
	size_t capacidad;
	int prioridad;
} ColaImpresion;


Archivo *generarArchivo(void);
void imprimirArchivo(void *dato);

int tienePrioridad(ColaImpresion *cola, Archivo *a, Archivo *b);
void heapifyArriba(ColaImpresion *cola, size_t i);
void heapifyAbajo(ColaImpresion *cola, size_t i);
void heapifyCompleto(ColaImpresion *cola);
void agregarArchivo(ColaImpresion *cola, Archivo *archivo);
Archivo *procesarArchivo(ColaImpresion *cola);
Archivo *eliminarArchivo(ColaImpresion *cola, size_t i);
void vaciarCola(ColaImpresion *cola);

void mostrarArreglo(ColaImpresion *cola, size_t limite);
void mostrarArbol(ColaImpresion *cola, size_t limite);


int main(void)
{
	ColaImpresion cola = {NULL, 0, 0, PRIORIDAD_MIN};
	int opcion, corre = 1;
	srand((unsigned)time(NULL));

	while(corre)
	{
		printf("\n\n ================ COLA DE IMPRESION ================");
		printf("\n Prioridad: %s | Archivos en cola: %llu",
			cola.prioridad == PRIORIDAD_MIN ? "MENOS paginas primero (heap minimo)"
			                                : "MAS paginas primero (heap maximo)",
			(unsigned long long)cola.cant);
		if(cola.cant)
		{
			printf("\n Primeros %d archivos:", VISTA_PREVIA);
			mostrarArreglo(&cola, VISTA_PREVIA);
			mostrarArbol(&cola, VISTA_PREVIA);
		}
		else
			printf("\n (cola vacia)");

		printf("\n\n [0] CAMBIAR PRIORIDAD");
		printf("\n [1] MOSTRAR COLA DE IMPRESION");
		printf("\n [2] AGREGAR ARCHIVO");
		printf("\n [3] PROCESAR/IMPRIMIR ARCHIVO");
		printf("\n [4] ELIMINAR ARCHIVO");
		printf("\n [5] ELIMINAR TODOS LOS ARCHIVOS");
		printf("\n [6] TERMINAR PROGRAMA");
		if(!inputEntero("\n Escoge opcion: ", &opcion))
			opcion = -1;

		switch(opcion)
		{
			case 0:
				cola.prioridad = -cola.prioridad;
				heapifyCompleto(&cola);
				printf("\n Prioridad cambiada: ahora se imprimen primero los archivos con %s paginas",
					cola.prioridad == PRIORIDAD_MIN ? "MENOS" : "MAS");
				break;

			case 1:
				if(!cola.cant)
				{
					printf("\n La cola de impresion esta vacia");
					break;
				}
				printf("\n --- Version arreglo ---");
				mostrarArreglo(&cola, cola.cant);
				printf("\n\n --- Version arbol ---");
				mostrarArbol(&cola, cola.cant);
				break;

			case 2:
			{
				Archivo *nuevo = generarArchivo();
				printf("\n Archivo generado: ");
				imprimirArchivo(nuevo);
				agregarArchivo(&cola, nuevo);
				printf("\n Agregado a la cola de impresion");
				break;
			}

			case 3:
			{
				Archivo *archivo = procesarArchivo(&cola);
				if(!archivo)
				{
					printf("\n La cola de impresion esta vacia");
					break;
				}
				printf("\n Imprimiendo: ");
				imprimirArchivo(archivo);
				printf("\n ... enviado a la impresora");
				free(archivo);
				break;
			}

			case 4:
			{
				if(!cola.cant)
				{
					printf("\n La cola de impresion esta vacia");
					break;
				}
				int indice;
				mostrarArreglo(&cola, cola.cant);
				while(1)
				{
					printf("\n Indice del archivo a eliminar (0 a %llu, -1 para cancelar): ",
						(unsigned long long)cola.cant - 1);
					if(inputEntero("", &indice) == 1 && indice >= -1 && indice < (int)cola.cant)
						break;
					printf(" Indice invalido");
				}
				if(indice == -1)
					break;
				Archivo *archivo = eliminarArchivo(&cola, (size_t)indice);
				printf("\n Eliminado: ");
				imprimirArchivo(archivo);
				free(archivo);
				break;
			}

			case 5:
				vaciarCola(&cola);
				printf("\n Se vacio la cola de impresion");
				break;

			case 6:
				vaciarCola(&cola);
				corre = 0;
				break;

			default:
				printf("\n Opcion invalida");
		}
	}

	printf("\n\n FIN DE PROGRAMA\n\n");
	return 0;
}



Archivo *generarArchivo(void)
{
	static const char *nombres[] = {
		"Tarea", "Reporte", "Factura", "Tesis", "Contrato", "Curriculum",
		"Presentacion", "Examen", "Carta", "Manual", "Recibo", "Horario"
	};
	static const char *extensiones[] = {".pdf", ".docx", ".xlsx", ".txt", ".pptx"};
	Archivo *a = malloc(sizeof(Archivo));
	snprintf(a->nombre, MAX_NOMBRE, "%s_%03d%s",
		nombres[rand() % (sizeof(nombres) / sizeof(nombres[0]))],
		rand() % 1000,
		extensiones[rand() % (sizeof(extensiones) / sizeof(extensiones[0]))]);
	a->paginas = rand() % 100 + 1;  /* 1 a 100 paginas */
	return a;
}

void imprimirArchivo(void *dato)
{
	Archivo *a = dato;
	printf("%s (%d pag)", a->nombre, a->paginas);
}


//Heap

// 1 si 'a' debe imprimirse antes que 'b' segun la prioridad actual
int tienePrioridad(ColaImpresion *cola, Archivo *a, Archivo *b)
{
	if(cola->prioridad == PRIORIDAD_MIN)
		return a->paginas < b->paginas;
	return a->paginas > b->paginas;
}

static void intercambiar(ColaImpresion *cola, size_t i, size_t j)
{
	Archivo *aux = cola->datos[i];
	cola->datos[i] = cola->datos[j];
	cola->datos[j] = aux;
}

// Sube el elemento mientras tenga mas prioridad que su padre
void heapifyArriba(ColaImpresion *cola, size_t i)
{
	while(i > 0)
	{
		size_t padre = (i - 1) / 2;
		if(!tienePrioridad(cola, cola->datos[i], cola->datos[padre]))
			break;
		intercambiar(cola, i, padre);
		i = padre;
	}
}

// Baja el elemento intercambiandolo con su hijo de mayor prioridad 
void heapifyAbajo(ColaImpresion *cola, size_t i)
{
	while(1)
	{
		size_t izq = 2 * i + 1, dch = 2 * i + 2, mejor = i;
		if(izq < cola->cant && tienePrioridad(cola, cola->datos[izq], cola->datos[mejor]))
			mejor = izq;
		if(dch < cola->cant && tienePrioridad(cola, cola->datos[dch], cola->datos[mejor]))
			mejor = dch;
		if(mejor == i)
			break;
		intercambiar(cola, i, mejor);
		i = mejor;
	}
}

// Reconstruye todo el heap: heapify desde el ultimo padre hasta la raiz 
void heapifyCompleto(ColaImpresion *cola)
{
	for(size_t i = cola->cant / 2; i-- > 0; )
		heapifyAbajo(cola, i);
}

// Inserta al final del arreglo y hace heapify hacia arriba
void agregarArchivo(ColaImpresion *cola, Archivo *archivo)
{
	if(cola->cant == cola->capacidad)
	{
		size_t nueva = cola->capacidad ? cola->capacidad * 2 : 4;
		Archivo **aux = realloc(cola->datos, nueva * sizeof(Archivo*));
		if(!aux)
		{
			printf("\n Sin memoria");
			free(archivo);
			return;
		}
		cola->datos = aux;
		cola->capacidad = nueva;
	}
	cola->datos[cola->cant] = archivo;
	heapifyArriba(cola, cola->cant);
	cola->cant++;
}

// Saca la raiz (mayor prioridad); el ultimo pasa a la raiz y baja 
Archivo *procesarArchivo(ColaImpresion *cola)
{
	if(!cola->cant)
		return NULL;
	return eliminarArchivo(cola, 0);
}

// Elimina el archivo en el indice i; el ultimo toma su lugar y se reacomoda
Archivo *eliminarArchivo(ColaImpresion *cola, size_t i)
{
	if(i >= cola->cant)
		return NULL;
	Archivo *archivo = cola->datos[i];
	cola->cant--;
	if(i < cola->cant)
	{
		cola->datos[i] = cola->datos[cola->cant];
		heapifyAbajo(cola, i);
		heapifyArriba(cola, i);
	}
	return archivo;
}

void vaciarCola(ColaImpresion *cola)
{
	for(size_t i = 0; i < cola->cant; i++)
		free(cola->datos[i]);
	free(cola->datos);
	cola->datos = NULL;
	cola->cant = 0;
	cola->capacidad = 0;
}



void mostrarArreglo(ColaImpresion *cola, size_t limite)
{
	size_t n = cola->cant < limite ? cola->cant : limite;
	printf("\n  %-6s %-28s %s", "Indice", "Documento", "Paginas");
	for(size_t i = 0; i < n; i++)
		printf("\n  [%2llu]   %-28s %3d", (unsigned long long)i, cola->datos[i]->nombre, cola->datos[i]->paginas);
	if(n < cola->cant)
		printf("\n  ... (%llu mas)", (unsigned long long)(cola->cant - n));
}

// Arma un arbol con los nodos del arreglo (hijos en 2i+1 y 2i+2) y lo imprime
void mostrarArbol(ColaImpresion *cola, size_t limite)
{
	size_t n = cola->cant < limite ? cola->cant : limite;
	if(!n)
		return;
	Nodoa **nodos = malloc(n * sizeof(Nodoa*));
	for(size_t i = 0; i < n; i++)
		nodos[i] = crearNodoa(cola->datos[i]);
	for(size_t i = 0; i < n; i++)
	{
		if(2 * i + 1 < n) nodos[i]->izq = nodos[2 * i + 1];
		if(2 * i + 2 < n) nodos[i]->dch = nodos[2 * i + 2];
	}
	Arbol arbol;
	arbol.raiz = nodos[0];
	arbol.cant = n;
	printf("\n\n");
	imprimirArbol(arbol, imprimirArchivo);
	printf("\n");
	for(size_t i = 0; i < n; i++)
		free(nodos[i]);  // solo los nodos; los archivos siguen en la cola 
	free(nodos);
}
