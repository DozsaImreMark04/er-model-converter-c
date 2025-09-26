#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#define MAX_LINE_LENGTH 256
#define MAX_FIELDS 50
#define MAX_NAME_LENGTH 50
#define MAX_ENTITIES 20

typedef struct {
    char name[MAX_NAME_LENGTH];
    char type[MAX_NAME_LENGTH];
    char length[MAX_NAME_LENGTH];
} Field;

typedef struct {
    char name[MAX_NAME_LENGTH];
    Field fields[MAX_FIELDS];
    int field_count;
    bool is_entity;
} Entity;

typedef struct {
    Entity entities[MAX_ENTITIES];
    int entity_count;
} ERModel;

const char* get_sql_type(const char* er_type) {
    if (strcmp(er_type, "INT") == 0) return "INTEGER";
    if (strcmp(er_type, "CHAR") == 0) return "CHAR";
    if (strcmp(er_type, "VARCHAR") == 0) return "VARCHAR";
    if (strcmp(er_type, "DATE") == 0) return "DATE";
    if (strcmp(er_type, "DECIMAL") == 0) return "DECIMAL";
    if (strcmp(er_type, "FLOAT") == 0) return "FLOAT";
    if (strcmp(er_type, "BOOLEAN") == 0) return "BOOLEAN";
    return "VARCHAR";
}

void trim(char* str) {
    int start = 0, end = strlen(str) - 1;
    
    while (isspace(str[start])) start++;
    while (end > start && isspace(str[end])) end--;
    
    if (start > 0) {
        memmove(str, str + start, end - start + 1);
    }
    
    str[end - start + 1] = '\0';
}

bool process_entity_or_relationship(char* line, ERModel* model, bool* current_is_entity, char* current_name) {
    char* token = strtok(line, " ");
    if (token == NULL) return false;
    
    if (strcmp(token, "ENTITÁS") == 0) {
        *current_is_entity = true;
        token = strtok(NULL, " ");
        if (token) {
            strcpy(current_name, token);
            trim(current_name);
            return true;
        }
    } else if (strcmp(token, "KAPCSOLAT") == 0) {
        *current_is_entity = false;
        token = strtok(NULL, " ");
        if (token) {
            strcpy(current_name, token);
            trim(current_name);
            return true;
        }
    }
    
    return false;
}

bool process_field(char* line, ERModel* model, bool current_is_entity, const char* current_name) {
    int current_index = -1;
    for (int i = 0; i < model->entity_count; i++) {
        if (strcmp(model->entities[i].name, current_name) == 0) {
            current_index = i;
            break;
        }
    }
    
    if (current_index == -1) {
        if (model->entity_count >= MAX_ENTITIES) {
            printf("Túl sok entitás/kapcsolat!\n");
            return false;
        }
        current_index = model->entity_count;
        strcpy(model->entities[current_index].name, current_name);
        model->entities[current_index].field_count = 0;
        model->entities[current_index].is_entity = current_is_entity;
        model->entity_count++;
    }
    
    Entity* current_entity = &model->entities[current_index];
    
    if (current_entity->field_count >= MAX_FIELDS) {
        printf("Túl sok mező az entitásban: %s\n", current_name);
        return false;
    }
    
    Field* field = &current_entity->fields[current_entity->field_count];
    
    char* colon_pos = strchr(line, ':');
    if (colon_pos == NULL) {
        return false;
    }
    
    *colon_pos = '\0';
    strcpy(field->name, line);
    trim(field->name);
    
    char* type_part = colon_pos + 1;
    trim(type_part);
    
    char* paren_start = strchr(type_part, '(');
    if (paren_start != NULL) {
        char* paren_end = strchr(paren_start, ')');
        if (paren_end != NULL) {
            *paren_start = '\0';
            strcpy(field->type, type_part);
            trim(field->type);
            
            *paren_end = '\0';
            strcpy(field->length, paren_start + 1);
            trim(field->length);
        } else {
            strcpy(field->type, type_part);
            field->length[0] = '\0';
        }
    } else {
        strcpy(field->type, type_part);
        field->length[0] = '\0';
    }
    
    current_entity->field_count++;
    return true;
}

bool parse_er_file(const char* filename, ERModel* model) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        printf("Hiba: Nem sikerült megnyitni a fájlt: %s\n", filename);
        return false;
    }
    
    char line[MAX_LINE_LENGTH];
    bool current_is_entity = true;
    char current_name[MAX_NAME_LENGTH] = "";
    model->entity_count = 0;
    
    while (fgets(line, sizeof(line), file)) {
        trim(line);
        
        if (strlen(line) == 0 || line[0] == '#') {
            continue;
        }
        
        if (strcmp(line, ")") == 0) {
            current_name[0] = '\0';
            continue;
        }
        
        if (strncmp(line, "ENTITÁS", 7) == 0 || strncmp(line, "KAPCSOLAT", 9) == 0) {
            if (!process_entity_or_relationship(line, model, &current_is_entity, current_name)) {
                printf("Hiba: Érvénytelen entitás/kapcsolat sor: %s\n", line);
            }
        }
        else if (strchr(line, ':') != NULL && strlen(current_name) > 0) {
            if (!process_field(line, model, current_is_entity, current_name)) {
                printf("Hiba: Érvénytelen mező sor: %s\n", line);
            }
        }
    }
    
    fclose(file);
    return true;
}

bool generate_output_file(const char* filename, ERModel* model) {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        printf("Hiba: Nem sikerült létrehozni a kimeneti fájlt: %s\n", filename);
        return false;
    }
    
    printf("Generált állomány struktúra:\n");
    
    for (int i = 0; i < model->entity_count; i++) {
        Entity* entity = &model->entities[i];
        
        fprintf(file, "%s.dat", entity->name);
        printf("%s.dat", entity->name);
        
        for (int j = 0; j < entity->field_count; j++) {
            Field* field = &entity->fields[j];
            const char* sql_type = get_sql_type(field->type);
            
            if (strlen(field->length) > 0) {
                fprintf(file, ",%s,%s(%s)", field->name, sql_type, field->length);
                printf(",%s,%s(%s)", field->name, sql_type, field->length);
            } else {
                fprintf(file, ",%s,%s", field->name, sql_type);
                printf(",%s,%s", field->name, sql_type);
            }
        }
        
        fprintf(file, "\n");
        printf("\n");
    }
    
    fclose(file);
    return true;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Használat: %s <input_file.er> <output_file.txt>\n", argv[0]);
        printf("Példa: %s modell.er kimenet.txt\n", argv[0]);
        return 1;
    }
    
    ERModel model;
    
    printf("ER modell konverziós program\n");
    printf("Bemeneti fájl: %s\n", argv[1]);
    printf("Kimeneti fájl: %s\n", argv[2]);
    
    if (!parse_er_file(argv[1], &model)) {
        printf("Hiba: A bemeneti fájl feldolgozása sikertelen!\n");
        return 1;
    }
    
    if (!generate_output_file(argv[2], &model)) {
        printf("Hiba: A kimeneti fájl létrehozása sikertelen!\n");
        return 1;
    }
    
    printf("Konverzió sikeres!\n");
    return 0;
}