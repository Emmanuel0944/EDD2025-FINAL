#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STR 128
#define DATAFILE "data.txt"

/* ---------- Estructuras ---------- */

typedef struct Pedido {
    int id;
    char destino[MAX_STR];
    int cantidad;
    struct Pedido *siguiente;
} Pedido;

typedef struct Lote {
    int fecha;                  // AAAAMMDD
    char producto[MAX_STR];
    int stock;
    Pedido *colaPedidos;        // cabeza de la cola FIFO
    int altura;
    struct Lote *izq;
    struct Lote *der;
} Lote;

/* ---------- Variables globales ---------- */

static int siguienteIDPedido = 1;

/* ---------- Funciones auxiliares AVL y utilidad ---------- */

int altura(Lote *n) { return n ? n->altura : 0; }
int maxInt(int a, int b) { return (a > b) ? a : b; }

/* Comparar claves: primero fecha, si iguales strcmp(producto) */
int compararClaves(int fechaA, const char *prodA, int fechaB, const char *prodB) {
    if (fechaA < fechaB) return -1;
    if (fechaA > fechaB) return 1;
    return strcmp(prodA, prodB);
}

Lote* nuevoLote(int fecha, const char *producto, int stock) {
    Lote *n = (Lote*) malloc(sizeof(Lote));
    if (!n) { perror("malloc"); exit(EXIT_FAILURE); }
    n->fecha = fecha;
    strncpy(n->producto, producto, MAX_STR-1); n->producto[MAX_STR-1] = '\0';
    n->stock = stock;
    n->colaPedidos = NULL;
    n->altura = 1;
    n->izq = n->der = NULL;
    return n;
}

Lote* rotarDerecha(Lote *y) {
    Lote *x = y->izq;
    Lote *T2 = x->der;
    x->der = y;
    y->izq = T2;
    y->altura = maxInt(altura(y->izq), altura(y->der)) + 1;
    x->altura = maxInt(altura(x->izq), altura(x->der)) + 1;
    return x;
}

Lote* rotarIzquierda(Lote *x) {
    Lote *y = x->der;
    Lote *T2 = y->izq;
    y->izq = x;
    x->der = T2;
    x->altura = maxInt(altura(x->izq), altura(x->der)) + 1;
    y->altura = maxInt(altura(y->izq), altura(y->der)) + 1;
    return y;
}

int getBalance(Lote *n) { return n ? altura(n->izq) - altura(n->der) : 0; }

/* Insertar por clave compuesta (fecha, producto). Si exacto existe -> rechaza */
Lote* insertarAVL(Lote *root, int fecha, const char *producto, int stock, int *ok) {
    if (!root) { *ok = 1; return nuevoLote(fecha, producto, stock); }
    int cmp = compararClaves(fecha, producto, root->fecha, root->producto);
    if (cmp < 0) root->izq = insertarAVL(root->izq, fecha, producto, stock, ok);
    else if (cmp > 0) root->der = insertarAVL(root->der, fecha, producto, stock, ok);
    else { *ok = 0; return root; } // ya existe exactamente fecha+producto

    root->altura = 1 + maxInt(altura(root->izq), altura(root->der));
    int balance = getBalance(root);

    if (balance > 1 && compararClaves(fecha, producto, root->izq->fecha, root->izq->producto) < 0) return rotarDerecha(root);
    if (balance < -1 && compararClaves(fecha, producto, root->der->fecha, root->der->producto) > 0) return rotarIzquierda(root);
    if (balance > 1 && compararClaves(fecha, producto, root->izq->fecha, root->izq->producto) > 0) {
        root->izq = rotarIzquierda(root->izq);
        return rotarDerecha(root);
    }
    if (balance < -1 && compararClaves(fecha, producto, root->der->fecha, root->der->producto) < 0) {
        root->der = rotarDerecha(root->der);
        return rotarIzquierda(root);
    }
    return root;
}

/* Buscar nodo exacto por fecha+producto */
Lote* buscarLote(Lote *root, int fecha, const char *producto) {
    if (!root) return NULL;
    int cmp = compararClaves(fecha, producto, root->fecha, root->producto);
    if (cmp == 0) return root;
    else if (cmp < 0) return buscarLote(root->izq, fecha, producto);
    else return buscarLote(root->der, fecha, producto);
}

/* Buscar por ID de lote estilo: no usamos ID global para lote; buscar por fecha+producto textual en interfaz */

/* Encontrar el mínimo (in-order) */
Lote* minimo(Lote *n) {
    Lote *actual = n;
    while (actual && actual->izq) actual = actual->izq;
    return actual;
}

/* Eliminar nodo por fecha+producto (liberar cola incluida) */
Lote* eliminarNodo(Lote *root, int fecha, const char *producto, int *ok) {
    if (!root) { *ok = 0; return root; }
    int cmp = compararClaves(fecha, producto, root->fecha, root->producto);
    if (cmp < 0) root->izq = eliminarNodo(root->izq, fecha, producto, ok);
    else if (cmp > 0) root->der = eliminarNodo(root->der, fecha, producto, ok);
    else {
        *ok = 1;
        // liberar cola de pedidos
        Pedido *p = root->colaPedidos;
        while (p) { Pedido *t = p; p = p->siguiente; free(t); }
        if (!root->izq || !root->der) {
            Lote *temp = root->izq ? root->izq : root->der;
            if (!temp) { free(root); root = NULL; }
            else { Lote copy = *temp; *root = copy; free(temp); }
        } else {
            Lote *succ = minimo(root->der);
            root->fecha = succ->fecha;
            strncpy(root->producto, succ->producto, MAX_STR-1); root->producto[MAX_STR-1]=0;
            root->stock = succ->stock;
            // transferir cola de sucesor
            // liberar cola actual (ya liberada arriba)
            root->colaPedidos = succ->colaPedidos;
            succ->colaPedidos = NULL;
            root->der = eliminarNodo(root->der, succ->fecha, succ->producto, ok);
        }
    }
    if (!root) return root;
    root->altura = 1 + maxInt(altura(root->izq), altura(root->der));
    int balance = getBalance(root);
    if (balance > 1 && getBalance(root->izq) >= 0) return rotarDerecha(root);
    if (balance > 1 && getBalance(root->izq) < 0) { root->izq = rotarIzquierda(root->izq); return rotarDerecha(root); }
    if (balance < -1 && getBalance(root->der) <= 0) return rotarIzquierda(root);
    if (balance < -1 && getBalance(root->der) > 0) { root->der = rotarDerecha(root->der); return rotarIzquierda(root); }
    return root;
}

/* Liberar árbol completo */
void liberarArbol(Lote *n) {
    if (!n) return;
    liberarArbol(n->izq);
    liberarArbol(n->der);
    Pedido *p = n->colaPedidos;
    while (p) { Pedido *t = p; p = p->siguiente; free(t); }
    free(n);
}

/* Recorre inorder y guarda nodos en array dinámico */
void inorderGuardarEnArray(Lote *root, Lote ***arr, int *size, int *cap) {
    if (!root) return;
    inorderGuardarEnArray(root->izq, arr, size, cap);
    if (*size >= *cap) { *cap = (*cap == 0) ? 8 : (*cap * 2); *arr = realloc(*arr, (*cap) * sizeof(Lote*)); if (!*arr){ perror("realloc"); exit(EXIT_FAILURE);} }
    (*arr)[(*size)++] = root;
    inorderGuardarEnArray(root->der, arr, size, cap);
}

/* Construye lista de nodos con stock>0 (in-order) */
Lote** listaNodosConStock(Lote *root, int *outCount) {
    Lote **arr = NULL; int size=0, cap=0;
    inorderGuardarEnArray(root, &arr, &size, &cap);
    Lote **lista = NULL; int c=0;
    for (int i=0;i<size;i++) if (arr[i]->stock > 0) {
        lista = realloc(lista, (c+1)*sizeof(Lote*));
        if (!lista){ perror("realloc"); exit(EXIT_FAILURE); }
        lista[c++] = arr[i];
    }
    free(arr);
    *outCount = c;
    return lista;
}

/* ---------- Gestión de pedidos (cola FIFO) ---------- */

Pedido* crearPedido(const char *destino, int cantidad) {
    Pedido *p = (Pedido*) malloc(sizeof(Pedido));
    if (!p) { perror("malloc"); exit(EXIT_FAILURE); }
    p->id = siguienteIDPedido++;
    strncpy(p->destino, destino, MAX_STR-1);
    p->destino[MAX_STR-1] = '\0';
    p->cantidad = cantidad;
    p->siguiente = NULL;
    return p;
}

void encolarPedido(Lote *lote, Pedido *p) {
    if (!lote || !p) return;
    if (!lote->colaPedidos) lote->colaPedidos = p;
    else {
        Pedido *it = lote->colaPedidos;
        while (it->siguiente) it = it->siguiente;
        it->siguiente = p;
    }
}

/* Contar pedidos en cola */
int contarPedidos(Lote *l) { int c=0; Pedido *it = l? l->colaPedidos : NULL; while(it){ c++; it=it->siguiente;} return c; }

/* Cancelar pedido por ID: recorre todo el árbol */
int cancelarPedidoPorID(Lote *root, int id) {
    if (!root) return 0;
    if (cancelarPedidoPorID(root->izq, id)) return 1;
    Pedido *prev = NULL, *it = root->colaPedidos;
    while (it) {
        if (it->id == id) {
            if (!prev) root->colaPedidos = it->siguiente;
            else prev->siguiente = it->siguiente;
            root->stock += it->cantidad;
            free(it);
            return 1;
        }
        prev = it; it = it->siguiente;
    }
    if (cancelarPedidoPorID(root->der, id)) return 1;
    return 0;
}

/* Mostrar pedido por ID (ayuda para el usuario) */
int mostrarPedidoPorID(Lote *root, int id) {
    if (!root) return 0;
    if (mostrarPedidoPorID(root->izq, id)) return 1;
    Pedido *it = root->colaPedidos;
    while (it) {
        if (it->id == id) {
            printf("Pedido ID %d -> Destino: %s | Cantidad: %d | Lote: %d / %s\n",
                   it->id, it->destino, it->cantidad, root->fecha, root->producto);
            return 1;
        }
        it = it->siguiente;
    }
    if (mostrarPedidoPorID(root->der, id)) return 1;
    return 0;
}

/* ---------- Operaciones del programa (interfaz) ---------- */

/* Leer entero seguro (consume caracteres sobrantes) */
int leerEntero() {
    int x;
    if (scanf("%d", &x) != 1) { while (getchar()!='\n'); return -1; }
    return x;
}

/* Recepción/inserción de lote */
void recepcionLote(Lote **root) {
    int fecha, cantidad;
    char producto[MAX_STR];

    printf("Recepción de Lote\n");
    printf("Ingrese fecha de vencimiento (AAAAMMDD): ");
    if (scanf("%d", &fecha) != 1) { while(getchar()!='\n'); printf("Entrada inválida.\n"); return; }
    while(getchar()!='\n');

    printf("Ingrese nombre del producto: ");
    if (!fgets(producto, sizeof(producto), stdin)) return;
    producto[strcspn(producto, "\n")] = '\0';

    printf("Ingrese cantidad (unidades): ");
    if (scanf("%d", &cantidad) != 1) { while(getchar()!='\n'); printf("Cantidad inválida.\n"); return; }

    int ok = 0;
    *root = insertarAVL(*root, fecha, producto, cantidad, &ok);
    if (ok) printf("Lote insertado: %s | fecha: %d | cantidad: %d\n", producto, fecha, cantidad);
    else printf("Ya existe un lote con esa fecha y producto. No se insertó.\n");
}

/* Registrar pedido: pregunta para usar siguiente lote si stock insuficiente */
void registrarPedido(Lote **root) {
    if (!*root) { printf("No hay lotes registrados.\n"); return; }
    char destino[MAX_STR];
    int cantidadSolicitada;
    printf("Registrar pedido de despacho\n");
    while(getchar()!='\n'); // limpiar buffer
    printf("Ingrese destino: ");
    if (!fgets(destino, sizeof(destino), stdin)) return;
    destino[strcspn(destino, "\n")] = '\0';
    printf("Ingrese cantidad solicitada: ");
    if (scanf("%d", &cantidadSolicitada) != 1) { while(getchar()!='\n'); printf("Cantidad inválida.\n"); return; }
    if (cantidadSolicitada <= 0) { printf("Cantidad debe ser positiva.\n"); return; }

    int restante = cantidadSolicitada;
    int count = 0;
    Lote **lista = listaNodosConStock(*root, &count);
    if (count == 0) { printf("No hay lotes con stock disponible.\n"); free(lista); return; }

    for (int i = 0; i < count && restante > 0; ++i) {
        Lote *l = lista[i];
        printf("Lote disponible -> Fecha: %d | Producto: %s | Stock: %d\n", l->fecha, l->producto, l->stock);
        if (l->stock >= restante) {
            Pedido *p = crearPedido(destino, restante);
            encolarPedido(l, p);
            l->stock -= restante;
            printf("Pedido ID %d encolado en lote %d/%s. Cantidad: %d. Stock remanente en lote: %d\n",
                   p->id, l->fecha, l->producto, p->cantidad, l->stock);
            restante = 0;
            break;
        } else {
            printf("El lote tiene %d unidades; solicita %d.\n", l->stock, restante);
            int opcion = -1;
            while (opcion != 0 && opcion != 1) {
                printf("¿Desea usar las %d unidades de este lote y buscar el siguiente? (1=Sí, 0=No): ", l->stock);
                if (scanf("%d", &opcion) != 1) { while(getchar()!='\n'); printf("Entrada inválida.\n"); opcion = -1; continue; }
            }
            if (opcion == 1) {
                Pedido *p = crearPedido(destino, l->stock);
                encolarPedido(l, p);
                restante -= l->stock;
                printf("Pedido parcial ID %d agregado (cantidad %d). Quedan %d por asignar.\n", p->id, p->cantidad, restante);
                l->stock = 0;
            } else {
                int cont = -1;
                while (cont != 0 && cont != 1) {
                    printf("¿Desea buscar el siguiente lote disponible? (1=Sí, 0=No): ");
                    if (scanf("%d", &cont) != 1) { while(getchar()!='\n'); printf("Entrada inválida.\n"); cont = -1; continue; }
                }
                if (!cont) break;
            }
        }
    }
    if (restante > 0) {
        printf("Pedido no completado. Quedaron %d unidades sin asignar.\n", restante);
    } else {
        printf("Pedido completado correctamente.\n");
    }
    free(lista);
}

/* Buscar lote por fecha+producto a partir de entradas del usuario */
Lote* buscarLoteInterfaz(Lote *root) {
    int fecha;
    char producto[MAX_STR];
    printf("Buscar Lote\n");
    printf("Ingrese fecha de vencimiento (AAAAMMDD): ");
    if (scanf("%d", &fecha) != 1) { while(getchar()!='\n'); printf("Entrada inválida.\n"); return NULL; }
    while(getchar()!='\n');
    printf("Ingrese nombre del producto: ");
    if (!fgets(producto, sizeof(producto), stdin)) return NULL;
    producto[strcspn(producto, "\n")] = '\0';
    return buscarLote(root, fecha, producto);
}

/* Mostrar lote encontrado en interfaz */
void mostrarLote(Lote *l) {
    if (!l) { printf("No existe ese lote.\n"); return; }
    printf("Lote encontrado -> Fecha: %d | Producto: %s | Stock: %d | Pedidos en cola: %d\n",
           l->fecha, l->producto, l->stock, contarPedidos(l));
    Pedido *p = l->colaPedidos;
    while (p) {
        printf("   Pedido ID %d | Destino: %s | Cantidad: %d\n", p->id, p->destino, p->cantidad);
        p = p->siguiente;
    }
}

/* Eliminar lote (por fecha+producto) */
void bajaLote(Lote **root) {
    if (!*root) { printf("Árbol vacío.\n"); return; }
    int fecha; char producto[MAX_STR];
    printf("Eliminar Lote\n");
    printf("Ingrese fecha de vencimiento (AAAAMMDD): ");
    if (scanf("%d", &fecha) != 1) { while(getchar()!='\n'); printf("Entrada inválida.\n"); return; }
    while(getchar()!='\n');
    printf("Ingrese nombre del producto: ");
    if (!fgets(producto, sizeof(producto), stdin)) return;
    producto[strcspn(producto, "\n")] = '\0';
    int ok = 0;
    *root = eliminarNodo(*root, fecha, producto, &ok);
    if (ok) printf("Lote %d / %s eliminado correctamente.\n", fecha, producto);
    else printf("No se encontró el lote con esos datos.\n");
}

/* Reporte in-order */
void reporteAux(Lote *n) {
    if (!n) return;
    reporteAux(n->izq);
    printf("Fecha: %d | Producto: %s | Stock: %d | Pedidos: %d\n", n->fecha, n->producto, n->stock, contarPedidos(n));
    Pedido *p = n->colaPedidos;
    while (p) {
        printf("   -> Pedido ID %d | Destino: %s | Cantidad: %d\n", p->id, p->destino, p->cantidad);
        p = p->siguiente;
    }
    reporteAux(n->der);
}
void reporte(Lote *root) {
    if (!root) { printf("No hay lotes registrados.\n"); return; }
    printf("Reporte de Lotes (In-Order):\n");
    reporteAux(root);
}

/* ---------- Guardar / Cargar (formato texto) ---------- */
/*
Formato data.txt:
linea1: siguienteIDPedido
linea2: numLotes
luego por cada lote (in-order):
fecha|producto|stock|numPedidos
seguido de numPedidos lineas:
id|destino|cantidad
*/
void guardarDatos(Lote *root) {
    FILE *f = fopen(DATAFILE, "w");
    if (!f) { perror("fopen guardar"); return; }
    Lote **arr = NULL; int size=0, cap=0;
    inorderGuardarEnArray(root, &arr, &size, &cap);
    fprintf(f, "%d\n", siguienteIDPedido);
    fprintf(f, "%d\n", size);
    for (int i=0;i<size;i++) {
        Lote *n = arr[i];
        int numP = contarPedidos(n);
        // reemplazar separadores en strings si existieran (no debería)
        char prod_clean[MAX_STR]; strncpy(prod_clean, n->producto, MAX_STR-1); prod_clean[MAX_STR-1]=0;
        for (char *q = prod_clean; *q; ++q) if (*q == '\n' || *q == '\r' || *q == '|') *q = ' ';
        fprintf(f, "%d|%s|%d|%d\n", n->fecha, prod_clean, n->stock, numP);
        Pedido *p = n->colaPedidos;
        while (p) {
            char dest_clean[MAX_STR]; strncpy(dest_clean, p->destino, MAX_STR-1); dest_clean[MAX_STR-1]=0;
            for (char *q = dest_clean; *q; ++q) if (*q == '\n' || *q == '\r' || *q == '|') *q = ' ';
            fprintf(f, "%d|%s|%d\n", p->id, dest_clean, p->cantidad);
            p = p->siguiente;
        }
    }
    free(arr);
    fclose(f);
    printf("Datos guardados en %s\n", DATAFILE);
}

char *trim_nl(char *s) { if (!s) return s; size_t L = strlen(s); while (L && (s[L-1]=='\n' || s[L-1]=='\r')) s[--L]=0; return s; }

void cargarDatos(Lote **root) {
    FILE *f = fopen(DATAFILE, "r");
    if (!f) { /* no existe archivo */ return; }
    char line[1024];
    if (!fgets(line, sizeof(line), f)) { fclose(f); return; }
    siguienteIDPedido = atoi(trim_nl(line));
    if (!fgets(line, sizeof(line), f)) { fclose(f); return; }
    int numLotes = atoi(trim_nl(line));
    for (int i=0;i<numLotes;i++) {
        if (!fgets(line, sizeof(line), f)) break;
        trim_nl(line);
        char *tok = strtok(line, "|");
        if (!tok) break;
        int fecha = atoi(tok);
        tok = strtok(NULL, "|"); if (!tok) break;
        char producto[MAX_STR]; strncpy(producto, tok, MAX_STR-1); producto[MAX_STR-1]=0;
        tok = strtok(NULL, "|"); if (!tok) break;
        int stock = atoi(tok);
        tok = strtok(NULL, "|"); if (!tok) break;
        int numP = atoi(tok);
        int ok = 0;
        *root = insertarAVL(*root, fecha, producto, stock, &ok);
        if (!ok) {
            // si existía, actualizar stock
            Lote *n = buscarLote(*root, fecha, producto);
            if (n) n->stock = stock;
        }
        Lote *thisNode = buscarLote(*root, fecha, producto);
        for (int j=0;j<numP;j++) {
            if (!fgets(line, sizeof(line), f)) break;
            trim_nl(line);
            char *t = strtok(line, "|"); if (!t) break;
            int id = atoi(t);
            t = strtok(NULL, "|"); if (!t) break;
            char destino[MAX_STR]; strncpy(destino, t, MAX_STR-1); destino[MAX_STR-1]=0;
            t = strtok(NULL, "|"); if (!t) break;
            int cantidad = atoi(t);
            Pedido *p = (Pedido*) malloc(sizeof(Pedido));
            if (!p) { perror("malloc"); exit(EXIT_FAILURE); }
            p->id = id;
            strncpy(p->destino, destino, MAX_STR-1); p->destino[MAX_STR-1]=0;
            p->cantidad = cantidad;
            p->siguiente = NULL;
            encolarPedido(thisNode, p);
        }
    }
    fclose(f);
    printf("Datos cargados desde %s (siguienteIDPedido=%d)\n", DATAFILE, siguienteIDPedido);
}

/* ---------- Menú y programa principal ---------- */

void mostrarMenu() {
    printf("\n===== SISTEMA LOGÍSTICO - MENÚ =====\n");
    printf("1. Recepción de lote (Insertar lote)\n");
    printf("2. Registrar pedido de despacho (Encolar)\n");
    printf("3. Buscar un lote por fecha+producto\n");
    printf("4. Eliminar lote (por fecha+producto)\n");
    printf("5. Cancelar pedido por ID\n");
    printf("6. Mostrar pedido por ID\n");
    printf("7. Reporte de estado (In-Order)\n");
    printf("8. Guardar datos (manual)\n");
    printf("9. Salir (guardar automáticamente)\n");
    printf("Seleccione opción: ");
}

int main(void) {
    Lote *root = NULL;
    cargarDatos(&root);
    int opcion = 0;
    do {
        mostrarMenu();
        if (scanf("%d", &opcion) != 1) { while(getchar()!='\n'); printf("Opción inválida.\n"); continue; }
        switch (opcion) {
            case 1: recepcionLote(&root); break;
            case 2: registrarPedido(&root); break;
            case 3: {
                Lote *r = buscarLoteInterfaz(root);
                if (r) mostrarLote(r); else printf("Lote no encontrado.\n");
            } break;
            case 4: bajaLote(&root); break;
            case 5: {
                printf("Ingrese ID del pedido a cancelar: ");
                int id; if (scanf("%d", &id) != 1) { while(getchar()!='\n'); printf("ID inválido.\n"); break; }
                if (cancelarPedidoPorID(root, id)) printf("Pedido ID %d cancelado. Stock restaurado.\n", id);
                else printf("No se encontró pedido con ID %d.\n", id);
            } break;
            case 6: {
                printf("Ingrese ID del pedido a mostrar: ");
                int id; if (scanf("%d", &id) != 1) { while(getchar()!='\n'); printf("ID inválido.\n"); break; }
                if (!mostrarPedidoPorID(root, id)) printf("No se encontró pedido con ID %d.\n", id);
            } break;
            case 7: reporte(root); break;
            case 8: guardarDatos(root); break;
            case 9:
                guardarDatos(root);
                liberarArbol(root);
                printf("Saliendo. Memoria liberada.\n");
                break;
            default: printf("Opción inválida.\n");
        }
    } while (opcion != 9);
    return 0;
}
