#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 64

typedef struct Document {
    int id;
    char name[NAME_LEN];
    int totalLines;
    int remainingLines;
    struct Document* next;
} Document;

typedef struct Printer {
    int id;
    int timePerLine;
    int lineProgress;
    Document* currentDoc;
    struct Printer* next;
} Printer;

typedef struct {
    Document* head;
    Document* tail;
} DocumentQueue;

typedef struct {
    Printer* head;
    int count;
} PrinterList;

static Document* createDocument(int id, const char* name, int lines) {
    Document* doc = (Document*)malloc(sizeof(Document));
    if (doc == NULL) {
        return NULL;
    }

    doc->id = id;
    strncpy(doc->name, name, NAME_LEN - 1);
    doc->name[NAME_LEN - 1] = '\0';
    doc->totalLines = lines;
    doc->remainingLines = lines;
    doc->next = NULL;
    return doc;
}

static void enqueueDocument(DocumentQueue* queue, Document* doc) {
    if (queue->tail == NULL) {
        queue->head = doc;
        queue->tail = doc;
    } else {
        queue->tail->next = doc;
        queue->tail = doc;
    }
}

static Document* dequeueDocument(DocumentQueue* queue) {
    Document* doc = queue->head;
    if (doc == NULL) {
        return NULL;
    }

    queue->head = doc->next;
    if (queue->head == NULL) {
        queue->tail = NULL;
    }
    doc->next = NULL;
    return doc;
}

static void pushFrontDocument(DocumentQueue* queue, Document* doc) {
    doc->next = queue->head;
    queue->head = doc;
    if (queue->tail == NULL) {
        queue->tail = doc;
    }
}

static Printer* createPrinter(int id, int timePerLine) {
    Printer* printer = (Printer*)malloc(sizeof(Printer));
    if (printer == NULL) {
        return NULL;
    }

    printer->id = id;
    printer->timePerLine = timePerLine;
    printer->lineProgress = 0;
    printer->currentDoc = NULL;
    printer->next = NULL;
    return printer;
}

static int addPrinter(PrinterList* printers, int id, int timePerLine) {
    Printer* printer = createPrinter(id, timePerLine);
    Printer* current = NULL;
    if (printer == NULL) {
        return 0;
    }

    if (printers->head == NULL) {
        printers->head = printer;
        printers->count++;
        return 1;
    }

    current = printers->head;
    while (current->next != NULL) {
        current = current->next;
    }
    current->next = printer;
    printers->count++;
    return 1;
}

static int removePrinter(PrinterList* printers, DocumentQueue* queue, int printerId) {
    Printer* prev = NULL;
    Printer* current = printers->head;

    while (current != NULL && current->id != printerId) {
        prev = current;
        current = current->next;
    }

    if (current == NULL) {
        return 0;
    }

    if (current->currentDoc != NULL) {
        pushFrontDocument(queue, current->currentDoc);
        current->currentDoc = NULL;
    }

    if (prev == NULL) {
        printers->head = current->next;
    } else {
        prev->next = current->next;
    }

    free(current);
    printers->count--;
    return 1;
}

static Printer* fastestAvailablePrinter(PrinterList* printers) {
    Printer* best = NULL;
    Printer* current = printers->head;

    while (current != NULL) {
        if (current->currentDoc == NULL) {
            if (best == NULL || current->timePerLine < best->timePerLine) {
                best = current;
            }
        }
        current = current->next;
    }

    return best;
}

static void dispatchDocuments(DocumentQueue* queue, PrinterList* printers) {
    Printer* printer = fastestAvailablePrinter(printers);
    while (queue->head != NULL && printer != NULL) {
        printer->currentDoc = dequeueDocument(queue);
        printer->lineProgress = 0;
        printf("Dispatch: documentul #%d (%s) -> imprimanta #%d\n",
               printer->currentDoc->id, printer->currentDoc->name, printer->id);
        printer = fastestAvailablePrinter(printers);
    }
}

static void updatePrinting(PrinterList* printers) {
    Printer* current = printers->head;
    while (current != NULL) {
        if (current->currentDoc != NULL) {
            current->lineProgress++;
            if (current->lineProgress >= current->timePerLine) {
                current->lineProgress = 0;
                current->currentDoc->remainingLines--;

                if (current->currentDoc->remainingLines <= 0) {
                    printf("Finalizat: documentul #%d (%s) pe imprimanta #%d\n",
                           current->currentDoc->id, current->currentDoc->name, current->id);
                    free(current->currentDoc);
                    current->currentDoc = NULL;
                }
            }
        }
        current = current->next;
    }
}

static int cancelDocument(DocumentQueue* queue, PrinterList* printers, int docId) {
    Document* prevDoc = NULL;
    Document* currentDoc = queue->head;
    Printer* printer = NULL;

    while (currentDoc != NULL) {
        if (currentDoc->id == docId) {
            if (prevDoc == NULL) {
                queue->head = currentDoc->next;
            } else {
                prevDoc->next = currentDoc->next;
            }
            if (queue->tail == currentDoc) {
                queue->tail = prevDoc;
            }
            printf("Anulat din coada de asteptare: documentul #%d (%s)\n",
                   currentDoc->id, currentDoc->name);
            free(currentDoc);
            return 1;
        }
        prevDoc = currentDoc;
        currentDoc = currentDoc->next;
    }

    printer = printers->head;
    while (printer != NULL) {
        if (printer->currentDoc != NULL && printer->currentDoc->id == docId) {
            printf("Anulat in timpul tiparirii: documentul #%d (%s) de pe imprimanta #%d\n",
                   printer->currentDoc->id, printer->currentDoc->name, printer->id);
            free(printer->currentDoc);
            printer->currentDoc = NULL;
            printer->lineProgress = 0;
            return 1;
        }
        printer = printer->next;
    }

    return 0;
}

static int isSystemIdle(DocumentQueue* queue, PrinterList* printers) {
    Printer* current = printers->head;
    if (queue->head != NULL) {
        return 0;
    }

    while (current != NULL) {
        if (current->currentDoc != NULL) {
            return 0;
        }
        current = current->next;
    }
    return 1;
}

static void printQueue(const DocumentQueue* queue) {
    const Document* current = queue->head;
    printf("Coada documente: ");
    if (current == NULL) {
        printf("(goala)\n");
        return;
    }

    while (current != NULL) {
        printf("[#%d %s, %d/%d randuri ramase] ",
               current->id, current->name, current->remainingLines, current->totalLines);
        current = current->next;
    }
    printf("\n");
}

static void printPrinters(const PrinterList* printers) {
    const Printer* current = printers->head;
    if (current == NULL) {
        printf("Imprimante: (niciuna activa)\n");
        return;
    }

    printf("Imprimante:\n");
    while (current != NULL) {
        if (current->currentDoc == NULL) {
            printf("  - Printer #%d (timp/rand=%d): LIBERA\n",
                   current->id, current->timePerLine);
        } else {
            printf("  - Printer #%d (timp/rand=%d): tipareste doc #%d (%s), %d randuri ramase\n",
                   current->id, current->timePerLine,
                   current->currentDoc->id, current->currentDoc->name,
                   current->currentDoc->remainingLines);
        }
        current = current->next;
    }
}

static void printSystemState(int tick, const DocumentQueue* queue, const PrinterList* printers) {
    printf("\n      TICK %d\n", tick);
    printQueue(queue);
    printPrinters(printers);
}

static void freeQueue(DocumentQueue* queue) {
    Document* current = queue->head;
    while (current != NULL) {
        Document* next = current->next;
        free(current);
        current = next;
    }
    queue->head = NULL;
    queue->tail = NULL;
}

static void freePrinters(PrinterList* printers) {
    Printer* current = printers->head;
    while (current != NULL) {
        Printer* next = current->next;
        if (current->currentDoc != NULL) {
            free(current->currentDoc);
        }
        free(current);
        current = next;
    }
    printers->head = NULL;
    printers->count = 0;
}

int main(void) {
    int tick = 0;
    DocumentQueue queue = { NULL, NULL };
    PrinterList printers = { NULL, 0 };

    if (!addPrinter(&printers, 1, 2) ||
        !addPrinter(&printers, 2, 1) ||
        !addPrinter(&printers, 3, 3)) {
        printf("Eroare: nu s-au putut initializa imprimantele.\n");
        freePrinters(&printers);
        return 1;
    }

    enqueueDocument(&queue, createDocument(101, "Raport_financiar", 8));
    enqueueDocument(&queue, createDocument(102, "Contract_client", 6));
    enqueueDocument(&queue, createDocument(103, "Proces_verbal", 10));
    enqueueDocument(&queue, createDocument(104, "Documentatie_API", 4));

    if (queue.head == NULL || queue.tail == NULL) {
        printf("Eroare: nu s-au putut aloca documentele initiale.\n");
        freeQueue(&queue);
        freePrinters(&printers);
        return 1;
    }

    while (!isSystemIdle(&queue, &printers) && tick < 60) {
        dispatchDocuments(&queue, &printers);
        printSystemState(tick, &queue, &printers);
        updatePrinting(&printers);

        if (tick == 3) {
            Document* bonusDoc = createDocument(105, "Oferta_tehnica", 7);
            if (bonusDoc != NULL) {
                enqueueDocument(&queue, bonusDoc);
                printf("Adaugat in timp real: documentul #105 (Oferta_tehnica)\n");
            }
        }

        if (tick == 5) {
            if (!cancelDocument(&queue, &printers, 103)) {
                printf("Documentul #103 nu a putut fi anulat (nu exista).\n");
            }
        }

        if (tick == 7) {
            if (removePrinter(&printers, &queue, 3)) {
                printf("Imprimanta #3 a fost scoasa din functiune.\n");
            }
        }

        if (tick == 9) {
            if (addPrinter(&printers, 4, 1)) {
                printf("Imprimanta #4 a fost adaugata in sistem.\n");
            }
        }

        tick++;
    }

    printSystemState(tick, &queue, &printers);
    printf("\nSimulare finalizata.\n");

    freeQueue(&queue);
    freePrinters(&printers);
    return 0;
}
