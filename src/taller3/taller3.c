#include <stdlib.h>
//recibe el puntero a la pila y un puntero a la funcion de comparacion
void ordenarPila(Pila *pila, int (*comparar( void *, void *)))
{
    // Crear una pila auxiliar para almacenar temporalmente los elementos ordenados
    Pila aux = inicializarPila(pila->limite);

    // Mientras la pila original no esté vacía, se extrae el elemento superior y se compara con los elementos de la pila auxiliar
    while (!pilaVacia(*pila)) {
        // Extraer el elemento superior de la pila original
        void *tmp = pop(pila);

        // Mientras la pila auxiliar no esté vacía y el elemento superior de la pila auxiliar sea mayor que el elemento extraído,
        // se mueve el elemento superior de la pila auxiliar a la pila original
        while (!pilaVacia(aux) && comparar(peek(aux), tmp) < 0) {
            push(pila, pop(&aux));
        }
        // Insertar el elemento extraído en la pila auxiliar
        push(&aux, tmp);   
    } 

    // Mover los elementos de la pila auxiliar de vuelta a la pila original
    while (!pilaVacia(aux)) {
        push(pila, pop(&aux));
    }
}