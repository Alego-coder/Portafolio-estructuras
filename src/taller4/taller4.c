void insertarArbolO(Arbol *arbol, void *dato)
{
    Nodoa *nuevo = malloc(sizeof(Nodoa));
    if (!nuevo) return;
    nuevo->dato = dato;
    nuevo->izq = nuevo->dch = NULL;

    if (arbol->raiz == NULL) {
        arbol->raiz = nuevo;
        arbol->cant++;
        return;
    }

    Nodoa *actual = arbol->raiz;
    while (1) {
        if (cmp(arbol, dato, actual->dato) < 0) {
            if (actual->izq == NULL) { actual->izq = nuevo; break; }
            actual = actual->izq;
        } else {
            if (actual->dch == NULL) { actual->dch = nuevo; break; }
            actual = actual->dch;
        }
    }
    arbol->cant++;
}

void flipArbol(Arbol *arbol)
{
    if (arbol->raiz == NULL) return;

    Pila pila = inicializarPila((int)arbol->cant);
    push(&pila, arbol->raiz);

    while (!pilaVacia(pila)) {
        Nodoa *n = (Nodoa *)pop(&pila);

        Nodoa *tmp = n->izq;
        n->izq = n->dch;
        n->dch = tmp;

        if (n->izq) push(&pila, n->izq);
        if (n->dch) push(&pila, n->dch);
    }

    arbol->invertido = !arbol->invertido;
}

void *buscarArbol(Arbol *arbol, void *dato)
{
    Nodoa *actual = arbol->raiz;

    while (actual != NULL) {
        int c = cmp(arbol, dato, actual->dato);
        if (c == 0)      return actual->dato;
        else if (c < 0)  actual = actual->izq;
        else             actual = actual->dch;
    }
    return NULL;
}