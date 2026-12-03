#include "HashQ.h"

/*
 * CORRECCIONES (misma interfaz que HashQ.h):
 *  - El sondeo tiene limite (k <= len). Antes, si la secuencia cuadratica no
 *    llegaba a una casilla libre, insertar/buscar/eliminar se ciclaban para siempre.
 *  - fn_insertKey regresa 0 si no encontro lugar.
 *  - remap usa un tamanio primo (con sondeo cuadratico en tamanio primo las
 *    posiciones k = 0..len/2 son todas distintas) y redondea hacia arriba para
 *    que el factor no quede por encima del maximo.
 *  - remap no hace nada si la tabla quedo vacia (antes dejaba len = 0 y
 *    la siguiente operacion dividia entre cero).
 *  - fn_hashQ toma la clave sin signo para no generar indices negativos.
 */

static int esPrimo(unsigned int n)
{
	if(n < 2)
		return 0;
	for(unsigned int d = 2; d * d <= n; d++)
		if(n % d == 0)
			return 0;
	return 1;
}

static unsigned int siguientePrimo(unsigned int n)
{
	while(!esPrimo(n))
		n++;
	return n;
}


int fn_hashQ(HashQTable hashtable,int key)
{
	return (unsigned int)key % hashtable.len;
}

int fn_rehashQ(HashQTable hashtable,int index,int k)
{
	return (index + (unsigned int)k*k) % hashtable.len;
}

int fn_insertKey(HashQTable *hashtable,void *data)
{
	int index,n_index,k=0,key;
	key = hashtable->folding(data);
	index = fn_hashQ(*hashtable,key);

	if( hashtable->table[index] == NULL || hashtable->table[index]==hashtable )
	{
		hashtable->table[index] = data;
		hashtable->cant++;
		if(hashtable->verbose)printf("\n K: %d",k);
		return 1;
	}
	else
	{
		k = 1;
		n_index = fn_rehashQ(*hashtable,index,k);

		while(hashtable->table[n_index] != NULL && hashtable->table[n_index] != hashtable)
		{
			k += 1;
			if( k > (int)hashtable->len )
			{
				if(hashtable->verbose)printf("\n K: %d (sin lugar)",k);
				return 0;
			}
			n_index = fn_rehashQ(*hashtable,index,k);

		}
		hashtable->table[n_index] = data;
		hashtable->cant++;
		if(hashtable->verbose)printf("\n K: %d",k);
		return 1;
	}
}


void* fn_searchKey(HashQTable *hashtable,void *data)
{
	int index,n_index,k=0,key;
	key = hashtable->folding(data);
	index = fn_hashQ(*hashtable,key);

	if(hashtable->table[index]==NULL)
		return NULL;
	void *dataTable = hashtable->table[index];

	if( hashtable!=dataTable && hashtable->comparar(dataTable,data) == 0 )
	{
		if(hashtable->verbose)printf("\n K: %d",k);
		return dataTable;
	}

	else
	{
		k = 1;
		n_index = fn_rehashQ(*hashtable,index,k);
		dataTable = hashtable->table[n_index];

		while(dataTable != NULL && k <= (int)hashtable->len )
		{
			if( hashtable!=dataTable &&  hashtable->comparar(dataTable,data) == 0)
			{
				if(hashtable->verbose)printf("\n K: %d",k);
				return dataTable;
			}
			k += 1;
			n_index = fn_rehashQ(*hashtable,index,k);
			dataTable = hashtable->table[n_index];
		}
		if(hashtable->verbose)printf("\n K: %d",k);
		return NULL;
	}
}


void* fn_deleteKey(HashQTable *hashtable,void *data)
{
	int index,n_index,k=0,key;
	key = hashtable->folding(data);
	index = fn_hashQ(*hashtable,key);

	if(hashtable->table[index]==NULL)
		return NULL;
	void *dataTable = hashtable->table[index];

	if( hashtable!=dataTable && hashtable->comparar(dataTable,data) == 0 )
	{
		if(hashtable->verbose)printf("\n K: %d",k);
		hashtable->table[index] = hashtable;
		hashtable->cant--;
		return dataTable;
	}

	else
	{
		k = 1;
		n_index = fn_rehashQ(*hashtable,index,k);
		dataTable = hashtable->table[n_index];

		while(dataTable != NULL && k <= (int)hashtable->len )
		{
			if(dataTable != hashtable && hashtable->comparar(dataTable,data) == 0)
			{
				if(hashtable->verbose)printf("\n K: %d",k);
				hashtable->table[n_index] = hashtable;
				hashtable->cant--;
				return dataTable;
			}
			k += 1;
			n_index = fn_rehashQ(*hashtable,index,k);
			dataTable = hashtable->table[n_index];
		}
		return NULL;
	}
}



void remap(HashQTable *hashtable)
{
	if( hashtable->cant == 0 || hashtable->len == 0 )
		return;
	float factor = hashtable->cant *100.0f / hashtable->len;
	if( factor > hashtable->max || factor < hashtable->min)
	{
		void *dataTable;
		void **oldTable = hashtable->table;
		int oldLen = hashtable->len;
		int oldCant = hashtable->cant;
		/* techo de cant*100/fixed, y despues el siguiente primo */
		unsigned int newLen = siguientePrimo( (oldCant*100 + hashtable->fixed - 1) / hashtable->fixed );
		while(1)
		{
			int inserted = 0, ok = 1;
			hashtable->len = newLen;
			hashtable->cant = 0;
			hashtable->table = calloc( hashtable->len  ,sizeof(void*));
			for(int i = 0; i < oldLen && ok ; i++)
			{
				dataTable= oldTable[i];
				if( dataTable!=hashtable && dataTable!=NULL)
				{
					ok = fn_insertKey(hashtable,oldTable[i]);
					inserted++;
				}
				if( inserted == oldCant)
					break;
			}
			if(ok)
				break;
			/* no cupo por el sondeo: se intenta con el siguiente primo */
			free(hashtable->table);
			newLen = siguientePrimo(newLen + 1);
		}
		free(oldTable);
	}
}
