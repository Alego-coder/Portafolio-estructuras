#ifndef ARBOLLIBROS_H
#define ARBOLLIBROS_H

#include <stddef.h>
#include "Libro.h"

/* Arbol binario ordenado donde se guardan los resultados de una busqueda */
typedef int (*fn_orden)(Libro*, Libro*);

typedef struct nodoLibro
{
	Libro *libro;
	struct nodoLibro *izq;
	struct nodoLibro *dch;
} NodoLibro;

typedef struct
{
	NodoLibro *raiz;
	size_t cant;
	fn_orden comparar;
} ArbolLibros;

ArbolLibros crearArbolLibros(fn_orden comparar);
void insertarArbolLibros(ArbolLibros *arbol, Libro *libro);
void visitarInsertar(Libro *libro, void *arbol);   /* para usarse con buscarTodos */
void imprimirArbolLibros(ArbolLibros *arbol);      /* recorrido en orden: ascendente */
void liberarArbolLibros(ArbolLibros *arbol);       /* recorrido postorden */

#endif
