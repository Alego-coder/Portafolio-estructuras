#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostring.h>
#include <ListaD.h>
#include "Cancion.h"


int pedirIndice(const char *mensaje,int min,int max,int *valor)
{
	int leido,res;
	while(1)
	{
		res = inputEntero((char*)mensaje,&leido);
		if(res == EOF)
			return 0;
		if(res == 1 && leido == -1)
			return 0;
		if(res == 1 && leido >= min && leido <= max)
		{
			*valor = leido;
			return 1;
		}
		printf("\n Opcion invalida, escribe un numero de %d a %d (-1 para cancelar)",min,max);
	}
}

int main(void)
{
    int option,corre_programa;
	ListaD lista = inicializarListaD();
	Nodod *actual = NULL;	
  
	Canciones canciones = cargarCanciones();
	corre_programa=1;
    while(corre_programa)
    {
        
        if(actual)
        {
			printf("\n Anterior:");
			if(actual->ant)
				imprimirCancion(actual->ant->dato);
			else
				printf(" (ninguna)");
        	printf(" >>REPRODUCIENDO:");
        	imprimirCancion(actual->dato);
			printf(" >> Siguiente:");
			if(actual->sig)
				imprimirCancion(actual->sig->dato);
			else
				printf(" (ninguna)");
        }
        else
        	printf("\n REPRODUCIENDO: (nada)");
        
        printf("\n[0] BUCLE (%s)",lista.circular ? "ACTIVADO" : "DESACTIVADO");
        printf("\n[1] ANTERIOR");
        printf("\n[2] SIGUIENTE");
        printf("\n[3] AGREGAR CANCION");
        printf("\n[4] MOSTRAR LISTA DE REPRODUCCION");
        printf("\n[5] QUITAR CANCION");
        printf("\n[6] REINICIAR REPRODUCCION");
        printf("\n[7] TERMINAR PROGRAMA");

        printf("\n Escoge opcion: ");
        if(!inputEntero("",&option))
        {
        	option = -2;
        }
		switch(option)
        {
        case 0:
                if(lista.circular)
                {
                	descircularD(&lista);
                	printf("\n Bucle desactivado");
                }
                else
                {
                	circularD(&lista);
                	printf("\n Bucle activado");
                }
                break;
        case 1:
                if(!actual)
                	printf("\n La lista de reproduccion esta vacia");
                else if(!actual->ant)
                	printf("\n Es la primera cancion (activa el bucle [0] para ir a la ultima)");
                else
                	actual = actual->ant;
                break;
        case 2:
                if(!actual)
                	printf("\n La lista de reproduccion esta vacia");
                else if(!actual->sig)
                	printf("\n Es la ultima cancion (activa el bucle [0] para volver a la primera)");
                else
                	actual = actual->sig;
                break;
        case 3:
        	{
				if(!lista.circular){
					printf("\n Activa el bucle [0] para poder agregar canciones");
					break;
				}

        		int indice,pos;
				imprimirCanciones(canciones);
				if(!pedirIndice("\n Selecciona la cancion: ",0,(int)canciones.cant-1,&indice))
					break;
				imprimirListaIFD(lista,imprimirCancion);
				printf("\n (0 = al inicio, %llu = al final)",(unsigned long long)lista.cant);
				if(!pedirIndice("\n Posicion donde agregarla: ",0,(int)lista.cant,&pos))
					break;
				Nodod *nuevo = insertarPosD(&lista,&canciones.cancion[indice],(size_t)pos);
				if(!actual)
					actual = nuevo;
				printf("\n Cancion agregada");
        	}
            break;
        case 4:
				imprimirListaIFD(lista,imprimirCancion);
                break;
        case 5:
        	{
        		int indice;
        		if(!lista.inicio)
        		{
        			printf("\n La lista de reproduccion esta vacia");
        			break;
        		}
				imprimirListaIFD(lista,imprimirCancion);
        		
        		if(!pedirIndice("\n Selecciona la cancion a quitar: ",0,(int)lista.cant-1,&indice))
        			break;
        		Nodod *quitar = lista.inicio;
        		for(int i = 0 ; i < indice ; i++)
        			quitar = quitar->sig;
        		
        		if(quitar == actual)
        		{
        			if(lista.cant == 1)
        				actual = NULL;
        			else
        				actual = quitar->sig ? quitar->sig : quitar->ant;
        		}
        		eliminarNodoD(&lista,quitar);
        		printf("\n Cancion eliminada");
        	}
            break;
        case 6:
                actual = lista.inicio;
                if(actual)
                	printf("\n Reproduccion reiniciada");
                else
                	printf("\n La lista de reproduccion esta vacia");
                break;
        case 7:
                corre_programa=0;
                break;
        default:
        		printf("\n Opcion invalida");
                break;
        }
		if(corre_programa)
		{
			printf("\nENTER PARA CONTINUAR...");
			clear_buffer();
		}
    }
    eliminarListaD(&lista,NULL);	
    printf("\n FIN DE PROGRAMA \n");
    return 0;
}
