#include "alumno.h"


Alumno *crearAlumno(size_t matricula)
{
	Alumno *nuevo = calloc(1,sizeof(Alumno));
	nuevo->matricula = matricula;
	inputCadena("Captura nombre: ",nuevo->nombre,MAX);
	inputEntero("Captura semestre: ",&nuevo->semestre);
	inputFloat("Captura promedio: ",&nuevo->promedio);
	return nuevo;
}


void imprimirAlumno(void *a)
{	
	Alumno alumno = *(Alumno*)a;
	printf("%-8u | ",alumno.matricula);
	printf("%-20s | ",alumno.nombre);
	printf("%3d | ",alumno.semestre);
	printf("%.2f | ",alumno.promedio);
}

int compararMatricula(void *a, void *b)
{
	Alumno *a1 = (Alumno*) a;
	Alumno *b1 = (Alumno*) b;
	if(a1->matricula> b1->matricula)
		return 1;
	else if(a1->matricula == b1->matricula)
		return 0;
	return -1;
}
int compararNombre(void *a, void *b)
{
	Alumno *a1 = (Alumno*) a;
	Alumno *b1 = (Alumno*) b;
	return strcmpIC(a1->nombre,b1->nombre);
}
int compararSemestre(void *a, void *b)
{
	Alumno *a1 = (Alumno*) a;
	Alumno *b1 = (Alumno*) b;
	if(a1->semestre > b1->semestre)
		return 1;
	else if(a1->semestre == b1->semestre)
		return 0;
	return -1;
}
int compararPromedio(void *a, void *b)
{
	Alumno *a1 = (Alumno*) a;
	Alumno *b1 = (Alumno*) b;
	if(a1->promedio > b1->promedio)
		return 1;
	else if(a1->promedio == b1->promedio)
		return 0;
	return -1;
}
