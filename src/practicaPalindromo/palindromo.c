#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostring.h>
#include <pila.h>

void verificarPalindromo(Pila *pila);
void verificarParentesis(Pila *pila);

int main(){

    Pila *pila = crearPila();

    int op=0;
    do
    {
        printf("\tMenu de operaciones\n");
        printf("1. Verificar si es palindromo\n");
        printf("2. Verificar parentesis\n");
        printf("3. Salir\n");
        inputEntero("Ingrese una opcion: ", &op);

        switch(op)
        {
            case 1:
                verificarPalindromo(pila);
                eliminarPila(pila, NULL);
                break;
            case 2:
                verificarParentesis(pila);
                eliminarPila(pila, NULL);
                break;
            case 3:
                printf("Adios causa\n");
                break;
            default:
                system("cls");
                printf("Opcion no valida\n");
        }

    } while (op!= 3);
    return 0;
   
}



void verificarPalindromo(Pila *pila)
{
    char *cadena = NULL;
    inputCadenaDinamica("Ingrese una cadena: ", &cadena, 100);
   
    int longitud = strlen(cadena);
    pila->limite = longitud;

    // Mete todos los caracteres a la pila
    for (int i = 0; i < longitud; i++)
    {
        if (cadena[i] != ' ') // Ignorar espacios
            push(pila, (void *)&cadena[i]);
        
    }

    int esPalindromo = 1;
    for (int i = 0; i < longitud; i++)
    {
        if(cadena[i] == ' ') // Ignorar espacios
            continue;
        char *letra = (char *)pop(pila);
        if (!letra || *letra != cadena[i])
        {
            esPalindromo = 0;
            break;
        }
    }

    if (esPalindromo)
        printf("La cadena es un palindromo\n");
    else
        printf("La cadena no es un palindromo\n");

    free(cadena);
}


void verificarParentesis(Pila *pila)
{
    char *cadena = NULL;
    inputCadenaDinamica("Ingrese una cadena: ", &cadena, 100);

    int longitud = strlen(cadena);
    pila->limite = longitud;
    int balanceado = 1;

    for (int i = 0; i < longitud; i++)
    {
        char c = cadena[i];

        // mete los de apertura a la pila
        if (c == '(' || c == '{' || c == '[')
        {
            push(pila, (void *)&cadena[i]);
        }
        // compara los de cierre con el tope de la pila
        else if (c == ')' || c == '}' || c == ']')
        {
            char *apertura = (char *)pop(pila);
            // cierre sin apertura, o que no corresponde
            if (!apertura ||
                (c == ')' && *apertura != '(') ||
                (c == '}' && *apertura != '{') ||
                (c == ']' && *apertura != '['))
            {
                balanceado = 0;
                break;
            }
        }
        // cualquier otro caracter se ignora
    }

    // si quedaron aperturas sin cerrar tampoco esta balanceado
    if (balanceado && !pilaVacia(*pila))
        balanceado = 0;

    if (balanceado)
        printf("Parentesis balanceados\n");
    else
        printf("Los parentesis no estan balanceados\n");

    free(cadena);
}