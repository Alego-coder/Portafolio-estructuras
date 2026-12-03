#include "ListaD.h"

/* Rompe el anillo para poder trabajar con la lista como lineal */
static void desenlazarCircular(ListaD *lista)
{
	if(lista->circular && lista->inicio)
	{
		lista->fin->sig = NULL;
		lista->inicio->ant = NULL;
	}
}

static void enlazarCircular(ListaD *lista)
{
	if(lista->circular && lista->inicio)
	{
		lista->fin->sig = lista->inicio;
		lista->inicio->ant = lista->fin;
	}
}

ListaD inicializarListaD(void)
{
	return (ListaD){.inicio=NULL,.fin=NULL,.cant=0,.orden=NINGUNO,.comparar=NULL,.circular=0};
}

void circularD(ListaD *lista)
{
	lista->circular = 1;
	enlazarCircular(lista);
}

void descircularD(ListaD *lista)
{
	desenlazarCircular(lista);
	lista->circular = 0;
}

void insertarOrdenadoD(ListaD *lista,void *dato)
{
	if(!lista->inicio || lista->comparar(dato,lista->inicio->dato) < 0)
		insertarInicioD(lista,dato);
	else if( lista->comparar(dato,lista->fin->dato) > 0)
		insertarFinalD(lista,dato);
	else
	{
		Nodod *nuevo = crearNodod(dato);
		Nodod *q = lista->inicio;
		Nodod *p = q->sig;
		while( lista->comparar(dato,p->dato) > 0) 
		{
			q = p;
			p = p->sig;
		}
		q->sig = nuevo;
		nuevo->ant = q;
		nuevo->sig = p;
		p->ant = nuevo;
		lista->cant++;
	}	
}

void imprimirListaIFD(ListaD lista,fn_imprimir imprimir)
{
	if(!lista.inicio) return;
	Nodod *aux = lista.inicio;
	do
	{
		printf("\n");
		imprimir(aux->dato);
		aux = aux->sig;
	}while( aux && aux!= lista.inicio);
}
void imprimirListaFID(ListaD lista,fn_imprimir imprimir)
{
	if(!lista.inicio) return;
	Nodod *aux = lista.fin;
	do
	{
		printf("\n");
		imprimir(aux->dato);
		aux = aux->ant;
	}while( aux && aux!= lista.fin);
}





void eliminarListaD(ListaD *lista,fn_free liberar)
{
	desenlazarCircular(lista);
	while(lista->inicio)
	{
		Nodod *aux = lista->inicio;
		lista->inicio = aux->sig;
		if(liberar)
			liberar(aux->dato);
		free(aux);
	}
	lista->fin = NULL;
	lista->cant = 0;
}

void insertarInicioD(ListaD *lista,void *dato)
{
	Nodod *nuevo = crearNodod(dato);
	desenlazarCircular(lista);
	if(!lista->inicio)
		lista->inicio = lista->fin = nuevo;
	else
	{
		nuevo->sig = lista->inicio;
		lista->inicio->ant = nuevo;
		lista->inicio = nuevo;
	}
	lista->cant++;
	enlazarCircular(lista);
}

void insertarFinalD(ListaD *lista,void *dato)
{
	Nodod *nuevo = crearNodod(dato);
	desenlazarCircular(lista);
	if(!lista->inicio)
		lista->inicio = lista->fin = nuevo;
	else
	{
		nuevo->ant = lista->fin;
		lista->fin->sig = nuevo;
		lista->fin = nuevo;
	}
	lista->cant++;
	enlazarCircular(lista);
}

/* Inserta el dato de modo que quede en la posicion pos (0 = inicio, cant = final).
   Si pos es mayor que cant se agrega al final. Regresa el nodo creado. */
Nodod* insertarPosD(ListaD *lista,void *dato,size_t pos)
{
	if(pos >= lista->cant)
	{
		insertarFinalD(lista,dato);
		return lista->fin;
	}
	if(pos == 0)
	{
		insertarInicioD(lista,dato);
		return lista->inicio;
	}
	desenlazarCircular(lista);
	Nodod *p = lista->inicio;
	for(size_t i = 0 ; i < pos ; i++)
		p = p->sig;
	Nodod *nuevo = crearNodod(dato);
	nuevo->ant = p->ant;
	nuevo->sig = p;
	p->ant->sig = nuevo;
	p->ant = nuevo;
	lista->cant++;
	enlazarCircular(lista);
	return nuevo;
}

/* Saca el nodo de la lista y lo libera (el dato NO se libera) */
void eliminarNodoD(ListaD *lista,Nodod *nodo)
{
	if(!lista->inicio || !nodo)
		return;
	desenlazarCircular(lista);
	if(nodo->ant)
		nodo->ant->sig = nodo->sig;
	else
		lista->inicio = nodo->sig;
	if(nodo->sig)
		nodo->sig->ant = nodo->ant;
	else
		lista->fin = nodo->ant;
	free(nodo);
	lista->cant--;
	enlazarCircular(lista);
}

void eliminarDatoD(ListaD *lista,void *dato,fn_comparar comparar)
{
	if(!lista->inicio || !comparar)
		return;
	Nodod *aux = lista->inicio;
	for(size_t i = 0 ; i < lista->cant ; i++ , aux = aux->sig)
	{
		if(comparar(dato,aux->dato) == 0)
		{
			eliminarNodoD(lista,aux);
			return;
		}
	}
}
int buscarDatoD(ListaD lista,void *dato,fn_comparar comparar)
{
	return 0;
}
void ordenarListaD(ListaD *lista,fn_comparar comparar,Orden orden)
{
	
}

