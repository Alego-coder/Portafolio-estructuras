#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <iostring.h>
#include <Nodo.h>
#include <Pila.h>
#include <arbol.h>

#define MAX_EXPRESION 256
#define MAX_NOMBRE 32


typedef enum { NUMERO, VARIABLE, OPERADOR, PAR_ABRE, PAR_CIERRA } TipoToken;

typedef struct
{
	TipoToken tipo;
	char op;                 
	double valor;            
	char nombre[MAX_NOMBRE]; 
} Token;

typedef struct
{
	char nombre[MAX_NOMBRE];
	double valor;
} Variable;

typedef struct
{
	char *texto;
	Token **tokens;  
	int ntokens;
	Token **postfix; 
	int npostfix;
	Arbol arbol;     
	Variable *vars;  
	int nvars;
	int valoresCapturados;
} Expresion;


int capturarExpresion(Expresion *e);
int tokenizar(const char *texto, Token ***tokens, int *n);
int validar(Token **tokens, int n);
void infixAPostfix(Expresion *e);
void postfixAArbol(Expresion *e);
void obtenerVariables(Expresion *e);
void capturarValores(Expresion *e);
int evaluar(Nodoa *nodo, Expresion *e, double *resultado);
void imprimirSustituida(Nodoa *nodo, Expresion *e, int esRaiz);
void imprimirToken(void *dato);
void liberarExpresion(Expresion *e);


int main(void)
{
	Expresion e = {0};
	int opcion, corre = 1;

	while(corre)
	{
		printf("\n\n ===== ARBOL DE EXPRESION =====");
		if(e.arbol.raiz)
			printf("\n Expresion actual: %s", e.texto);
		printf("\n [1] Capturar expresion");
		printf("\n [2] Mostrar postfix y arbol de expresion");
		printf("\n [3] Capturar valores de las variables");
		printf("\n [4] Evaluar expresion");
		printf("\n [5] Terminar programa");
		if(!inputEntero("\n Escoge opcion: ", &opcion))
			opcion = -1;

		if(opcion >= 2 && opcion <= 4 && !e.arbol.raiz)
		{
			printf("\n Primero captura una expresion [1]");
			continue;
		}

		switch(opcion)
		{
			case 1:
				if(capturarExpresion(&e))
				{
					printf("\n Expresion valida");
					printf("\n Postfix:");
					for(int i = 0; i < e.npostfix; i++)
						imprimirToken(e.postfix[i]);
				}
				break;

			case 2:
				printf("\n Infix:   %s", e.texto);
				printf("\n Postfix:");
				for(int i = 0; i < e.npostfix; i++)
					imprimirToken(e.postfix[i]);
				printf("\n\n Arbol de expresion:\n\n");
				imprimirArbol(e.arbol, imprimirToken);
				break;

			case 3:
				capturarValores(&e);
				break;

			case 4:
			{
				if(!e.valoresCapturados)
					capturarValores(&e);
				double resultado;
				printf("\n Resultado = ");
				imprimirSustituida(e.arbol.raiz, &e, 1);
				if(evaluar(e.arbol.raiz, &e, &resultado))
					printf(" = %g", resultado);
				else
					printf("\n Error: division entre cero");
				break;
			}

			case 5:
				corre = 0;
				break;

			default:
				printf("\n Opcion invalida");
		}
	}

	liberarExpresion(&e);
	printf("\n\n FIN DE PROGRAMA\n\n");
	return 0;
}



int capturarExpresion(Expresion *e)
{
	char *texto = NULL;
	if(!inputCadenaDinamica("\n Expresion: ", &texto, MAX_EXPRESION))
		return 0;  // inputCadenaDinamica ya libero la cadena

	Token **tokens = NULL;
	int n = 0;
	if(!tokenizar(texto, &tokens, &n) || !validar(tokens, n))
	{
		for(int i = 0; i < n; i++)
			free(tokens[i]);
		free(tokens);
		free(texto);
		return 0;
	}

	// La expresion es valida: reemplaza a la anterior
	liberarExpresion(e);
	e->texto = texto;
	e->tokens = tokens;
	e->ntokens = n;
	infixAPostfix(e);
	postfixAArbol(e);
	obtenerVariables(e);
	return 1;
}


// Separa la cadena en numeros, variables, operadores y parentesis
int tokenizar(const char *texto, Token ***tokens, int *n)
{
	int len = strlen(texto);
	*tokens = malloc(sizeof(Token*) * (len + 1));
	*n = 0;

	for(int i = 0; i < len; )
	{
		char c = texto[i];
		if(isspace((unsigned char)c))
		{
			i++;
			continue;
		}

		Token *t = calloc(1, sizeof(Token));
		(*tokens)[(*n)++] = t;

		if(isalpha((unsigned char)c) || c == '_')
		{
			int k = 0;
			while(i < len && (isalnum((unsigned char)texto[i]) || texto[i] == '_'))
			{
				if(k < MAX_NOMBRE - 1)
					t->nombre[k++] = texto[i];
				i++;
			}
			t->nombre[k] = '\0';
			t->tipo = VARIABLE;
		}
		else if(isdigit((unsigned char)c) || c == '.')
		{
			char *fin;
			t->valor = strtod(&texto[i], &fin);
			if(fin == &texto[i])
			{
				printf("\n Error: numero invalido en la posicion %d", i + 1);
				return 0;
			}
			i = fin - texto;
			t->tipo = NUMERO;
		}
		else if(strchr("+-*/^", c))
		{
			t->tipo = OPERADOR;
			t->op = c;
			i++;
		}
		else if(c == '(' || c == ')')
		{
			t->tipo = (c == '(') ? PAR_ABRE : PAR_CIERRA;
			t->op = c;
			i++;
		}
		else
		{
			printf("\n Error: caracter '%c' no valido en la posicion %d", c, i + 1);
			return 0;
		}
	}
	if(*n == 0)
	{
		printf("\n Error: la expresion esta vacia");
		return 0;
	}
	return 1;
}



int validar(Token **tokens, int n)
{
	Pila pila = inicializarPila(-1);
	int esperaOperando = 1;  //1 = sigue un operando o '(' ; 0 = sigue operador o ')'
	int ok = 1;

	for(int i = 0; i < n && ok; i++)
	{
		Token *t = tokens[i];
		switch(t->tipo)
		{
			case NUMERO:
			case VARIABLE:
				if(!esperaOperando)
				{
					printf("\n Error: falta un operador antes de '");
					if(t->tipo == VARIABLE)
						printf("%s'", t->nombre);
					else
						printf("%g'", t->valor);
					ok = 0;
				}
				esperaOperando = 0;
				break;

			case PAR_ABRE:
				if(!esperaOperando)
				{
					printf("\n Error: falta un operador antes de '('");
					ok = 0;
				}
				push(&pila, t);
				break;

			case PAR_CIERRA:
				if(esperaOperando)
				{
					if(i > 0 && tokens[i-1]->tipo == PAR_ABRE)
						printf("\n Error: parentesis vacios '()'");
					else
						printf("\n Error: el operador '%c' no tiene operando derecho", tokens[i-1]->op);
					ok = 0;
				}
				else if(!pop(&pila))
				{
					printf("\n Error: parentesis no balanceados (sobra un ')')");
					ok = 0;
				}
				break;

			case OPERADOR:
				if(esperaOperando)
				{
					printf("\n Error: el operador '%c' no tiene operando izquierdo", t->op);
					ok = 0;
				}
				esperaOperando = 1;
				break;
		}
	}

	if(ok && esperaOperando)
	{
		printf("\n Error: el operador '%c' no tiene operando derecho", tokens[n-1]->op);
		ok = 0;
	}
	if(ok && !pilaVacia(pila))
	{
		printf("\n Error: parentesis no balanceados (falta un ')')");
		ok = 0;
	}
	eliminarPila(&pila, NULL);
	return ok;
}



int precedencia(char op)
{
	switch(op)
	{
		case '^': return 3;
		case '*':
		case '/': return 2;
		case '+':
		case '-': return 1;
	}
	return 0;
}

void infixAPostfix(Expresion *e)
{
	Pila pila = inicializarPila(-1);
	e->postfix = malloc(sizeof(Token*) * e->ntokens);
	e->npostfix = 0;

	for(int i = 0; i < e->ntokens; i++)
	{
		Token *t = e->tokens[i];
		switch(t->tipo)
		{
			case NUMERO:
			case VARIABLE:
				e->postfix[e->npostfix++] = t;
				break;
			case PAR_ABRE:
				push(&pila, t);
				break;
			case PAR_CIERRA:
				while(((Token*)peek(pila))->tipo != PAR_ABRE)
					e->postfix[e->npostfix++] = pop(&pila);
				pop(&pila);  // descarta el '('
				break;
			case OPERADOR:
				// '^' es asociativo por la derecha, los demas por la izquierda 
				while(!pilaVacia(pila))
				{
					Token *tope = peek(pila);
					if(tope->tipo != OPERADOR)
						break;
					int pt = precedencia(tope->op), pa = precedencia(t->op);
					if(pt > pa || (pt == pa && t->op != '^'))
						e->postfix[e->npostfix++] = pop(&pila);
					else
						break;
				}
				push(&pila, t);
				break;
		}
	}
	while(!pilaVacia(pila))
		e->postfix[e->npostfix++] = pop(&pila);
}



void postfixAArbol(Expresion *e)
{
	Pila pila = inicializarPila(-1);
	for(int i = 0; i < e->npostfix; i++)
	{
		Nodoa *nodo = crearNodoa(e->postfix[i]);
		if(e->postfix[i]->tipo == OPERADOR)
		{
			nodo->dch = pop(&pila);
			nodo->izq = pop(&pila);
		}
		push(&pila, nodo);
	}
	e->arbol.raiz = pop(&pila);
	e->arbol.cant = e->npostfix;
}



// Lista de variables sin repetir 
void obtenerVariables(Expresion *e)
{
	e->vars = malloc(sizeof(Variable) * e->ntokens);
	e->nvars = 0;
	e->valoresCapturados = 0;
	for(int i = 0; i < e->ntokens; i++)
	{
		if(e->tokens[i]->tipo != VARIABLE)
			continue;
		int repetida = 0;
		for(int j = 0; j < e->nvars && !repetida; j++)
			repetida = strcmp(e->vars[j].nombre, e->tokens[i]->nombre) == 0;
		if(!repetida)
		{
			strcpy(e->vars[e->nvars].nombre, e->tokens[i]->nombre);
			e->vars[e->nvars].valor = 0;
			e->nvars++;
		}
	}
}

void capturarValores(Expresion *e)
{
	char mensaje[MAX_NOMBRE + 8];
	for(int i = 0; i < e->nvars; i++)
	{
		sprintf(mensaje, "\n %s = ", e->vars[i].nombre);
		while(!inputDouble(mensaje, &e->vars[i].valor))
			printf(" Valor invalido, escribe un numero");
	}
	e->valoresCapturados = 1;
}

double valorVariable(Expresion *e, const char *nombre)
{
	for(int i = 0; i < e->nvars; i++)
		if(strcmp(e->vars[i].nombre, nombre) == 0)
			return e->vars[i].valor;
	return 0;
}



// Recorre el arbol en postorden: evalua hijos y luego aplica el operador 
int evaluar(Nodoa *nodo, Expresion *e, double *resultado)
{
	Token *t = nodo->dato;
	if(t->tipo == NUMERO)
	{
		*resultado = t->valor;
		return 1;
	}
	if(t->tipo == VARIABLE)
	{
		*resultado = valorVariable(e, t->nombre);
		return 1;
	}

	double a, b;
	if(!evaluar(nodo->izq, e, &a) || !evaluar(nodo->dch, e, &b))
		return 0;
	switch(t->op)
	{
		case '+': *resultado = a + b; break;
		case '-': *resultado = a - b; break;
		case '*': *resultado = a * b; break;
		case '/':
			if(b == 0)
				return 0;
			*resultado = a / b;
			break;
		case '^': *resultado = pow(a, b); break;
	}
	return 1;
}


// Imprime la expresion con los valores sustituidos 
void imprimirSustituida(Nodoa *nodo, Expresion *e, int esRaiz)
{
	Token *t = nodo->dato;
	if(t->tipo != OPERADOR)
	{
		double v = (t->tipo == NUMERO) ? t->valor : valorVariable(e, t->nombre);
		printf(v < 0 ? "(%g)" : "%g", v);
		return;
	}
	if(!esRaiz)
		printf("(");
	imprimirSustituida(nodo->izq, e, 0);
	printf("%c", t->op);
	imprimirSustituida(nodo->dch, e, 0);
	if(!esRaiz)
		printf(")");
}


void imprimirToken(void *dato)
{
	Token *t = dato;
	switch(t->tipo)
	{
		case NUMERO:   printf(" %g", t->valor); break;
		case VARIABLE: printf(" %s", t->nombre); break;
		default:       printf(" %c", t->op); break;
	}
}


// Libera el arbol en postorden y todo lo demas
void liberarArbol(Nodoa *nodo)
{
	if(!nodo)
		return;
	liberarArbol(nodo->izq);
	liberarArbol(nodo->dch);
	free(nodo);
}

void liberarExpresion(Expresion *e)
{
	liberarArbol(e->arbol.raiz);
	for(int i = 0; i < e->ntokens; i++)
		free(e->tokens[i]);
	free(e->tokens);
	free(e->postfix);
	free(e->vars);
	free(e->texto);
	memset(e, 0, sizeof(*e));
}
