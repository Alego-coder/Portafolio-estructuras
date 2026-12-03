#include <stdio.h>
#include <stdlib.h>
#include "ArbolLibros.h"

ArbolLibros crearArbolLibros(fn_orden comparar)
{
	ArbolLibros arbol = {NULL, 0, comparar};
	return arbol;
}

/* Menores a la izquierda, mayores o iguales a la derecha */
void insertarArbolLibros(ArbolLibros *arbol, Libro *libro)
{
	NodoLibro **actual = &arbol->raiz;
	while(*actual)
		actual = (arbol->comparar(libro, (*actual)->libro) < 0) ? &(*actual)->izq : &(*actual)->dch;
	*actual = calloc(1, sizeof(NodoLibro));
	(*actual)->libro = libro;
	arbol->cant++;
}

void visitarInsertar(Libro *libro, void *arbol)
{
	insertarArbolLibros((ArbolLibros*)arbol, libro);
}

static void enOrden(NodoLibro *nodo, int *n)
{
	if(!nodo)
		return;
	enOrden(nodo->izq, n);
	printf("\n %3d. ", ++(*n));
	imprimirLibro(nodo->libro);
	enOrden(nodo->dch, n);
}

void imprimirArbolLibros(ArbolLibros *arbol)
{
	int n = 0;
	if(!arbol->raiz)
	{
		printf("\n No se encontraron libros");
		return;
	}
	printf("\n %4s %-18s | %-41s | %-25s | %-4s | %s", "#", "ISBN", "TITULO", "AUTOR", "ANIO", "ESTADO");
	enOrden(arbol->raiz, &n);
	printf("\n\n %llu libro(s) encontrado(s)", (unsigned long long)arbol->cant);
}

static void postorden(NodoLibro *nodo)
{
	if(!nodo)
		return;
	postorden(nodo->izq);
	postorden(nodo->dch);
	free(nodo);  /* solo el nodo; los libros pertenecen al acervo */
}

void liberarArbolLibros(ArbolLibros *arbol)
{
	postorden(arbol->raiz);
	arbol->raiz = NULL;
	arbol->cant = 0;
}
