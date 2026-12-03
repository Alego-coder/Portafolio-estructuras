#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostring.h>
#include <Lista.h>
#include "alumno.h"

void registrar(Lista *lista);
void reordenar(Lista *lista);
void buscar(Lista *lista);
void borrar(Lista *lista);
int pedirCriterio(const char *accion);
fn_comparar comparadorDe(int criterio);

int main(void)
{
	Lista lista = inicializarLista();
	int op = 0;

	ordenarLista(&lista,compararMatricula,ASCENDENTE);

	while(op != 6)
	{
		printf("\n\tMenu de opciones ");
		printf("\n1.-Registrar alumno");
		printf("\n2.-Desplegar alumnos");
		printf("\n3.-Reordenar");
		printf("\n4.-Buscar alumno");
		printf("\n5.-Borrar alumno");
		printf("\n6.-Finalizar programa");
		if(!inputEntero("\nIngresa una opcion: ",&op))
			op = 0;

		switch(op)
		{
			case 1: registrar(&lista);
				break;
			case 2: imprimirLista(lista,imprimirAlumno);
				break;
			case 3: reordenar(&lista);
				break;
			case 4: buscar(&lista);
				break;
			case 5: borrar(&lista);
				break;
			case 6: break;
			default: printf("\nOpcion invalida");
				break;
		}
	}

	eliminarLista(&lista,free);
	printf("\n\n FIN DE PROGRAMA :)\n");
	return 0;
}

Alumno *buscarPorMatricula(Lista *lista,unsigned int matricula)
{
	Alumno clave;
	clave.matricula = matricula;
	for(Nodo *aux = lista->inicio ; aux ; aux = aux->sig)
		if(compararMatricula(&clave,aux->dato) == 0)
			return aux->dato;
	return NULL;
}

/* Pide el miembro de Alumno a usar. Devuelve 1..4, o 0 si es invalido */
int pedirCriterio(const char *accion)
{
	int criterio = 0;
	printf("\n%s por:",accion);
	printf("\n1.-Matricula");
	printf("\n2.-Nombre");
	printf("\n3.-Semestre");
	printf("\n4.-Promedio");
	if(!inputEntero("\nSelecciona: ",&criterio) || criterio < 1 || criterio > 4)
	{
		printf("\nCriterio invalido");
		return 0;
	}
	return criterio;
}

fn_comparar comparadorDe(int criterio)
{
	switch(criterio)
	{
		case 1: return compararMatricula;
		case 2: return compararNombre;
		case 3: return compararSemestre;
		default: return compararPromedio;
	}
}

void registrar(Lista *lista)
{
	unsigned int matricula;
	if(!inputEnteroSinSigno("Ingresa la matricula: ",&matricula))
	{
		printf("\nMatricula invalida");
		return;
	}
	if(buscarPorMatricula(lista,matricula))
	{
		printf("\nMatricula ya registrada");
		return;
	}
	Alumno *nuevo = crearAlumno(matricula);
	insertarOrdenado(lista,nuevo);
}

void reordenar(Lista *lista)
{
	int criterio = pedirCriterio("Reordenar");
	if(!criterio)
		return;
	ordenarLista(lista,comparadorDe(criterio),ASCENDENTE);
	imprimirLista(*lista,imprimirAlumno);
}

void buscar(Lista *lista)
{
	Alumno clave;
	int criterio = pedirCriterio("Buscar");
	int encontrados = 0;
	if(!criterio)
		return;

	switch(criterio)
	{
		case 1:
			if(!inputEnteroSinSigno("Matricula a buscar: ",&clave.matricula)) return;
			break;
		case 2:
			inputCadena("Nombre a buscar: ",clave.nombre,MAX);
			break;
		case 3:
			if(!inputEntero("Semestre a buscar: ",&clave.semestre)) return;
			break;
		default:
			if(!inputFloat("Promedio a buscar: ",&clave.promedio)) return;
			break;
	}

	fn_comparar comparar = comparadorDe(criterio);
	for(Nodo *aux = lista->inicio ; aux ; aux = aux->sig)
	{
		if(comparar(&clave,aux->dato) == 0)
		{
			if(!encontrados++)
				printf("\n");
			imprimirAlumno(aux->dato);
			printf("\n");
		}
	}
	if(!encontrados)
		printf("\nAlumno no encontrado");
}

void borrar(Lista *lista)
{
	unsigned int matricula;
	if(!inputEnteroSinSigno("Matricula del alumno a borrar: ",&matricula))
	{
		printf("\nMatricula invalida");
		return;
	}
	Alumno *alumno = buscarPorMatricula(lista,matricula);
	if(!alumno)
	{
		printf("\nAlumno no encontrado");
		return;
	}
	eliminarDato(lista,alumno,compararMatricula);
	free(alumno);
	printf("\nAlumno eliminado");
}
