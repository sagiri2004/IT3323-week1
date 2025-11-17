#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#define MAX_WORD_LEN 100
#define MAX_STOP_WORDS 1000
#define HASH_TABLE_SIZE 20000 
#define INITIAL_LINE_CAPACITY 8 
#define OUTPUT_FILENAME "index_output.txt"

typedef struct {
    char word[MAX_WORD_LEN];
    int count;
    int* lines;
    int lineCount;
    int lineCapacity;
} WordEntry;

char stopWords[MAX_STOP_WORDS][MAX_WORD_LEN];
int globalStopWordCount = 0;
WordEntry indexTable[HASH_TABLE_SIZE];
int globalWordCount = 0;

unsigned long hashFunction(const char* str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash;
}

void loadStopWords(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("Error: Cannot open stopw.txt");
        return;
    }
    while (globalStopWordCount < MAX_STOP_WORDS &&
           fscanf(file, "%s", stopWords[globalStopWordCount]) == 1) {
        globalStopWordCount++;
    }
    fclose(file);
}

bool isStopWord(const char* word) {
    for (int i = 0; i < globalStopWordCount; i++) {
        if (strcmp(word, stopWords[i]) == 0) {
            return true;
        }
    }
    return false;
}

void addLineToEntry(WordEntry* entry, int line) {
    if (entry->lineCount > 0 && entry->lines[entry->lineCount - 1] == line) {
        return;
    }

    if (entry->lineCount == entry->lineCapacity) {
        int newCapacity = (entry->lineCapacity == 0) ? INITIAL_LINE_CAPACITY : entry->lineCapacity * 2;
        int* newLines = (int*)realloc(entry->lines, newCapacity * sizeof(int));
        
        if (newLines == NULL) {
            perror("Error: Cannot realloc memory for line array");
            return;
        }
        entry->lines = newLines;
        entry->lineCapacity = newCapacity;
    }

    entry->lines[entry->lineCount] = line;
    entry->lineCount++;
}

void addWordToIndex(const char* word, int line) {
    unsigned long hash = hashFunction(word);
    
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        unsigned int index = (hash + i) % HASH_TABLE_SIZE;
        
        WordEntry* entry = &indexTable[index];

        if (entry->word[0] == '\0') {
            strncpy(entry->word, word, MAX_WORD_LEN - 1);
            entry->count = 1;
            entry->lineCount = 0;
            entry->lineCapacity = 0;
            entry->lines = NULL;

            addLineToEntry(entry, line);
            globalWordCount++;
            return;
        }

        if (strcmp(entry->word, word) == 0) {
            entry->count++;
            addLineToEntry(entry, line);
            return;
        }

    }

    fprintf(stderr, "Error: Hash table is full. Skipping word '%s'\n", word);
}


void processWord(char* word, int line, bool firstCharIsUpper, bool wordBeganAfterPunctuation) {
    bool isProperNoun = (firstCharIsUpper && !wordBeganAfterPunctuation);
    if (isProperNoun) {
        return;
    }
    if (isStopWord(word)) {
        return;
    }
    addWordToIndex(word, line);
}

void processFile(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open text file '%s'\n", filename);
        exit(1);
    }

    int c;
    char currentWord[MAX_WORD_LEN];
    int charIndex = 0;
    int currentLine = 1;

    bool isAfterPunctuation = true;
    bool firstCharIsUpper = false;
    bool wordBeganAfterPunctuation = false;

    while ((c = fgetc(file)) != EOF) {
        if (isalpha(c)) {
            if (charIndex == 0) {
                firstCharIsUpper = isupper(c);
                wordBeganAfterPunctuation = isAfterPunctuation;
            }
            if (charIndex < MAX_WORD_LEN - 1) {
                currentWord[charIndex++] = tolower(c);
            }
            isAfterPunctuation = false;
        } else {
            if (charIndex > 0) {
                currentWord[charIndex] = '\0';
                processWord(currentWord, currentLine, firstCharIsUpper, wordBeganAfterPunctuation);
                charIndex = 0;
            }

            if (c == '.' || c == '?' || c == '!') {
                isAfterPunctuation = true;
            } else if (c == '\n') {
                currentLine++;
                isAfterPunctuation = true;
            } else if (isspace(c)) {
            } else {
                isAfterPunctuation = false;
            }
        }
    }

    if (charIndex > 0) {
        currentWord[charIndex] = '\0';
        processWord(currentWord, currentLine, firstCharIsUpper, wordBeganAfterPunctuation);
    }

    fclose(file);
}

int compareWordEntries(const void* a, const void* b) {
    WordEntry* entryA = *(WordEntry**)a;
    WordEntry* entryB = *(WordEntry**)b;
    return strcmp(entryA->word, entryB->word);
}

void printEntryToStream(FILE* stream, const WordEntry* entry) {
    if (stream == NULL) {
        return;
    }

    fprintf(stream, "%s %d", entry->word, entry->count);

    for (int j = 0; j < entry->lineCount; j++) {
        fprintf(stream, ",%d", entry->lines[j]);
    }
    fprintf(stream, "\n");
}

void printIndex() {
    WordEntry* sortedEntries[globalWordCount];
    int count = 0;

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (indexTable[i].word[0] != '\0') {
            if (count < globalWordCount) {
                 sortedEntries[count] = &indexTable[i];
                 count++;
            }
        }
    }

    qsort(sortedEntries, globalWordCount, sizeof(WordEntry*), compareWordEntries);

    FILE* outputFile = fopen(OUTPUT_FILENAME, "w");
    if (outputFile == NULL) {
        perror("Error: Cannot open output file '" OUTPUT_FILENAME "'");
    }

    for (int i = 0; i < globalWordCount; i++) {
        WordEntry* entry = sortedEntries[i];

        printEntryToStream(stdout, entry);
        printEntryToStream(outputFile, entry);
    }

    if (outputFile != NULL) {
        fclose(outputFile);
    }
}


void freeMemory() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        if (indexTable[i].lines != NULL) {
            free(indexTable[i].lines);
        }
    }
}

void initHashTable() {
    memset(indexTable, 0, sizeof(indexTable));
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        return 1; 
    }

    char* textFilename = argv[1];
    char* stopwFilename = "stopw.txt"; 

    initHashTable();

    loadStopWords(stopwFilename);

    processFile(textFilename);
    printIndex();
    freeMemory();
    return 0;
}