#ifndef LISTAD_H
#define LISTAD_H

#include <stdio.h>
#include <stdlib.h>
#include <Nodo.h>

typedef struct
{	
	Nodod *inicio;
	Nodod *fin;
	size_t cant;
	Orden orden;
	fn_comparar comparar;	
	int circular;	/* 1 = fin->sig apunta a inicio e inicio->ant apunta a fin */
}ListaD;

ListaD inicializarListaD(void);
void insertarOrdenadoD(ListaD *lista,void *dato);
void imprimirListaIFD(ListaD lista,fn_imprimir imprimir);
void imprimirListaFID(ListaD lista,fn_imprimir imprimir);
void eliminarListaD(ListaD *lista,fn_free liberar);
void eliminarDatoD(ListaD *lista,void *dato,fn_comparar comparar);
void eliminarNodoD(ListaD *lista,Nodod *nodo);
void insertarInicioD(ListaD *lista,void *dato);
void insertarFinalD(ListaD *lista,void *dato);
Nodod* insertarPosD(ListaD *lista,void *dato,size_t pos);
void circularD(ListaD *lista);
void descircularD(ListaD *lista);
int buscarDatoD(ListaD lista,void *dato,fn_comparar comparar);
void ordenarListaD(ListaD *lista,fn_comparar comparar,Orden orden);



#endif
