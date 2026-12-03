#include <stdio.h>
#include <stdlib.h>
#include <Pila.h>
#include <iostring.h>
#include "Laberinto.h"



Pila* resolverLab(Laberinto lab, Coordenada origen,Coordenada destino);
void imprimirCamino(Pila *pila);

int main(void)
{
    Laberinto lab = crear_laberinto();
	//Movimientos mov;
	Coordenada origen = {1,1}; 
	Coordenada destino = {25,24};
	unsigned int nuevasCoor = 0;	
	inputEnteroSinSigno("\n Nuevas coordenadas? (1:SI 0:NO) : ",&nuevasCoor);
	if(nuevasCoor)
	{
		inputEntero("\n Captura Origen X: ",&origen.x);
		inputEntero(" Captura Origen Y: ",&origen.y);
		inputEntero("\n Captura Destino X: ",&destino.x);
		inputEntero(" Captura Destino Y: ",&destino.y);
	}
	setOrigen(lab,origen);
	setDestino(lab,destino);	
	
	Pila *pila = resolverLab(lab,origen,destino);
	
	imprimirLab(lab);
	if( pilaVacia(*pila) )
		printf("\n\n No existe un camino de A hacia B");
	else
	{
		printf("\n\n Camino de A hacia B:");
		imprimirCamino(pila);
	}
	liberarLaberinto(lab);
	eliminarPila(pila,free);
	free(pila);
    printf("\n\n FIN DE PROGRAMA\n\n");
    return 0;
}


void imprimirCamino(Pila *pila)
{
	Pila aux = inicializarPila(-1);
	while( !pilaVacia(*pila) )
		pushN(&aux,popN(pila));
	imprimirPila(aux,imprimirCoordenada);
	while( !pilaVacia(aux) )
		pushN(pila,popN(&aux));
}

static int esAdyacente(Coordenada a,Coordenada b)
{
	int dx = abs(a.x - b.x);
	int dy = abs(a.y - b.y);
	return (dx + dy) == 1;
}


Pila* resolverLab(Laberinto lab, Coordenada origen,Coordenada destino)
{
	Pila *pila = crearPila();
	*pila = inicializarPila(-1);	
	Coordenada *punto;
	Movimientos mov;
	
	punto = crearCoordenada(origen.x,origen.y);
	push(pila,punto);	
	
	while( !pilaVacia(*pila))
	{
		printf("\n Presione enter para continuar....");
		clear_buffer();
		imprimirLab(lab);		
		punto = (Coordenada*)peek(*pila);
		
		if( compararCoordenada(punto,&destino) )
			break;
		
		if( lab[punto->x][punto->y] == '*' )
			lab[punto->x][punto->y] = '.';
		
		if( esAdyacente(*punto,destino) )
		{
			push(pila,crearCoordenada(destino.x,destino.y));
			continue;
		}
		
		mov = movimientosPosibles(lab,*punto);
		imprimirMovimientos(mov);
		
		if( bloqueado(mov) )
		{
			if( lab[punto->x][punto->y] == '.' )
				lab[punto->x][punto->y] = 'o';
			free( pop(pila) );
		}
		else
		{
			Coordenada sig = *punto;
			if( mov.right )		sig.y++;
			else if( mov.left )	sig.y--;
			else if( mov.down )	sig.x++;
			else				sig.x--;
			push(pila,crearCoordenada(sig.x,sig.y));
		}
	}
	return pila;
}
