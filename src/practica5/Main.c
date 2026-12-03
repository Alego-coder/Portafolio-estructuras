#include <stdio.h>
#include <stdlib.h>
#include <iostring.h>
#include <arbol.h>
#include <Nodo.h>

int *crearEntero(int);
void imprimir(void*);

//Operaciones del arbol binario de busqueda 
int insertar(Arbol *arbol, int valor);
int eliminar(Arbol *arbol, int valor);
int alturaNodo(Nodoa *nodo);
int factorEquilibrio(Nodoa *nodo);
int estaBalanceado(Nodoa *nodo);
void equilibrar(Arbol *arbol);
void liberarPostorden(Nodoa *nodo);


int main(void)
{
	Arbol arbol;
	arbol.raiz = NULL;
	arbol.cant = 0;
	arbol.orden = ASCENDENTE;

	int opcion, valor, corre = 1;

	while(corre)
	{
		printf("\n\n ===== ARBOL BINARIO ORDENADO =====");
		printf("\n [1] Insertar en Arbol");
		printf("\n [2] Eliminar dato en Arbol");
		printf("\n [3] Equilibrar el Arbol");
		printf("\n [4] Mostrar Arbol");
		printf("\n [5] Terminar programa");
		if(!inputEntero("\n Escoge opcion: ", &opcion))
			opcion = -1;

		switch(opcion)
		{
			case 1:
				if(!inputEntero("\n Valor a insertar: ", &valor))
				{
					printf("\n Valor invalido");
					break;
				}
				if(insertar(&arbol, valor))
					printf("\n %d insertado", valor);
				else
					printf("\n El %d ya existe en el arbol", valor);
				break;

			case 2:
				if(!arbol.raiz)
				{
					printf("\n El arbol esta vacio");
					break;
				}
				if(!inputEntero("\n Valor a eliminar: ", &valor))
				{
					printf("\n Valor invalido");
					break;
				}
				if(eliminar(&arbol, valor))
					printf("\n %d eliminado", valor);
				else
					printf("\n El %d no existe en el arbol", valor);
				break;

			case 3:
				if(!arbol.raiz)
				{
					printf("\n El arbol esta vacio");
					break;
				}
				printf("\n Factor de equilibrio de la raiz: %d", factorEquilibrio(arbol.raiz));
				if(estaBalanceado(arbol.raiz))
					printf("\n El arbol ya esta balanceado (FE entre -1 y 1 en todos los nodos)");
				else
				{
					equilibrar(&arbol);
					printf("\n Arbol equilibrado por reconstruccion total");
					printf("\n Nuevo factor de equilibrio de la raiz: %d", factorEquilibrio(arbol.raiz));
				}
				break;

			case 4:
				if(!arbol.raiz)
				{
					printf("\n El arbol esta vacio");
					break;
				}
				printf("\n Nodos: %llu | Altura: %d | FE raiz: %d | %s\n\n",
					(unsigned long long)arbol.cant, alturaNodo(arbol.raiz),
					factorEquilibrio(arbol.raiz),
					estaBalanceado(arbol.raiz) ? "BALANCEADO" : "NO BALANCEADO");
				imprimirArbol(arbol, imprimir);
				printf("\n\n Orden:");
				imprimirOrden(arbol, imprimir, ORDEN);
				break;

			case 5:
				printf("\n Liberando memoria (POSTORDEN)...");
				liberarPostorden(arbol.raiz);
				arbol.raiz = NULL;
				arbol.cant = 0;
				corre = 0;
				break;

			default:
				printf("\n Opcion invalida");
		}
	}

	printf("\n\n FIN DE PROGRAMA\n\n");
	return 0;
}


int *crearEntero(int num)
{
	int *dato = calloc(1,sizeof(int));
	*dato = num;
	return dato;
}

void imprimir(void *dato)
{
	printf("%d",*(int*)dato);
}


// menores a la izquierda, mayores a la derecha. No acepta repetidos. 
int insertar(Arbol *arbol, int valor)
{
	Nodoa **actual = &arbol->raiz;
	while(*actual)
	{
		int dato = *(int*)(*actual)->dato;
		if(valor == dato)
			return 0;
		actual = (valor < dato) ? &(*actual)->izq : &(*actual)->dch;
	}
	*actual = crearNodoa(crearEntero(valor));
	arbol->cant++;
	return 1;
}


// Busca el valor y lo elimina reestructurando el arbol.
int eliminar(Arbol *arbol, int valor)
{
	Nodoa **actual = &arbol->raiz;
	while(*actual && *(int*)(*actual)->dato != valor)
		actual = (valor < *(int*)(*actual)->dato) ? &(*actual)->izq : &(*actual)->dch;

	if(!*actual)
		return 0;

	Nodoa *borrar = *actual;

	if(borrar->izq && borrar->dch)
	{
		// Dos hijos: se reemplaza por el menor de la rama derecha (sucesor)
		Nodoa **sucesor = &borrar->dch;
		while((*sucesor)->izq)
			sucesor = &(*sucesor)->izq;
		swapNodoa(borrar, *sucesor);
		borrar = *sucesor;
		*sucesor = borrar->dch;
	}
	else
	{
		// Cero o un hijo: el hijo toma su lugar
		*actual = borrar->izq ? borrar->izq : borrar->dch;
	}

	free(borrar->dato);
	free(borrar);
	arbol->cant--;
	return 1;
}


int alturaNodo(Nodoa *nodo)
{
	if(!nodo)
		return 0;
	int hi = alturaNodo(nodo->izq);
	int hd = alturaNodo(nodo->dch);
	return (hi > hd ? hi : hd) + 1;
}

// FE = altura(derecha) - altura(izquierda)
int factorEquilibrio(Nodoa *nodo)
{
	if(!nodo)
		return 0;
	return alturaNodo(nodo->dch) - alturaNodo(nodo->izq);
}

// Balanceado si TODOS los nodos tienen FE entre -1 y 1		
int estaBalanceado(Nodoa *nodo)
{
	if(!nodo)
		return 1;
	int fe = factorEquilibrio(nodo);
	return fe >= -1 && fe <= 1 && estaBalanceado(nodo->izq) && estaBalanceado(nodo->dch);
}


// Balanceo por reconstruccion total 

// Guarda los nodos en ORDEN 
static void guardarEnOrden(Nodoa *nodo, Nodoa **nodos, size_t *i)
{
	if(!nodo)
		return;
	guardarEnOrden(nodo->izq, nodos, i);
	nodos[(*i)++] = nodo;
	guardarEnOrden(nodo->dch, nodos, i);
}

// El elemento de en medio es la raiz; cada mitad forma un subarbol 
static Nodoa *construir(Nodoa **nodos, int inicio, int fin)
{
	if(inicio > fin)
		return NULL;
	int medio = (inicio + fin) / 2;
	Nodoa *raiz = nodos[medio];
	raiz->izq = construir(nodos, inicio, medio - 1);
	raiz->dch = construir(nodos, medio + 1, fin);
	return raiz;
}

void equilibrar(Arbol *arbol)
{
	if(!arbol->raiz)
		return;
	Nodoa **nodos = malloc(arbol->cant * sizeof(Nodoa*));
	size_t n = 0;
	guardarEnOrden(arbol->raiz, nodos, &n);
	arbol->raiz = construir(nodos, 0, (int)n - 1);
	free(nodos);
}


// Libera hijos primero y despues el padre (POSTORDEN) 
void liberarPostorden(Nodoa *nodo)
{
	if(!nodo)
		return;
	liberarPostorden(nodo->izq);
	liberarPostorden(nodo->dch);
	printf(" %d", *(int*)nodo->dato);
	free(nodo->dato);
	free(nodo);
}
