#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#define CLOSESOCK closesocket
#else
#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define CLOSESOCK close
#endif

#define MAX 100
#define SUBJECTS 3
#define MAX_ASSIGN 5
#define SUBJECT_TOTAL 100
#define ASSIGN_TOTAL 10
#define PASS_PERCENT 40.0
#define MIN_ATTENDANCE 75.0
#define MAGIC 0x534D5333
#define PORT 8080
#define BUFSZ 20000

struct Student {
    char roll[20];
    char name[50];
    float marks[SUBJECTS];
    float assignment[MAX_ASSIGN];
    int totalClasses;
    int attended;
};

struct Student list[MAX];
int count = 0;

void addStudent();
void displayStudents();
void searchStudent();
void updateStudent();
void deleteStudent();

void addAssignment();
void calculateMarks();
void calculatePercentage();
void generateResult();
void startServer();

void clearBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int readInt() {
    int value;
    while (scanf("%d", &value) != 1) {
        clearBuffer();
        printf("Invalid input. Enter a number: ");
    }
    return value;
}

float readFloat() {
    float value;
    while (scanf("%f", &value) != 1) {
        clearBuffer();
        printf("Invalid input. Enter a number: ");
    }
    return value;
}

void readText(char *text, int size) {
    fgets(text, size, stdin);
    text[strcspn(text, "\n")] = '\0';
}

void readRoll(char *roll) {
    readText(roll, 20);
    for (int i = 0; roll[i]; i++) roll[i] = toupper((unsigned char)roll[i]);
}

void loadData() {
    FILE *fp = fopen("students.dat", "rb");
    if (fp == NULL) return;
    int magic = 0, n = 0;
    if (fread(&magic, sizeof(int), 1, fp) != 1 || magic != MAGIC ||
        fread(&n, sizeof(int), 1, fp) != 1 || n < 0 || n > MAX ||
        fread(list, sizeof(struct Student), n, fp) != (size_t)n) {
        printf("Note: old or invalid students.dat was ignored.\n");
        fclose(fp);
        return;
    }
    count = n;
    fclose(fp);
}

void saveData() {
    FILE *fp = fopen("students.dat", "wb");
    if (fp == NULL) {
        printf("Error: Could not save data!\n");
        return;
    }
    int magic = MAGIC;
    fwrite(&magic, sizeof(int), 1, fp);
    fwrite(&count, sizeof(int), 1, fp);
    fwrite(list, sizeof(struct Student), count, fp);
    fclose(fp);
}

int findStudent(const char *roll) {
    for (int i = 0; i < count; i++) {
        if (strcmp(list[i].roll, roll) == 0) return i;
    }
    return -1;
}

int askForStudent() {
    char roll[20];
    printf("Enter Roll No: ");
    readRoll(roll);
    int i = findStudent(roll);
    if (i == -1) printf("Student not found!\n");
    return i;
}

float getSubjectTotal(struct Student s) {
    float total = 0;
    for (int i = 0; i < SUBJECTS; i++) total += s.marks[i];
    return total;
}

float getAssignmentTotal(struct Student s) {
    float total = 0;
    for (int i = 0; i < MAX_ASSIGN; i++) {
        if (s.assignment[i] >= 0) total += s.assignment[i];
    }
    return total;
}

int countAssignments(struct Student s) {
    int n = 0;
    for (int i = 0; i < MAX_ASSIGN; i++) {
        if (s.assignment[i] >= 0) n++;
    }
    return n;
}

float getTotalMarks(struct Student s) {
    return getSubjectTotal(s) + getAssignmentTotal(s);
}

float getMaxMarks() {
    return SUBJECTS * SUBJECT_TOTAL + MAX_ASSIGN * ASSIGN_TOTAL;
}

float getPercentage(struct Student s) {
    return (getTotalMarks(s) * 100.0f) / getMaxMarks();
}

float getAttendance(struct Student s) {
    if (s.totalClasses == 0) return 0;
    return (s.attended * 100.0f) / s.totalClasses;
}

const char* getResult(struct Student s) {
    for (int i = 0; i < SUBJECTS; i++) {
        if (s.marks[i] < PASS_PERCENT) return "FAIL";
    }
    if (getPercentage(s) < PASS_PERCENT) return "FAIL";
    return "PASS";
}

const char* getGrade(struct Student s) {
    float p = getPercentage(s);
    if (strcmp(getResult(s), "FAIL") == 0) return "F";
    if (p >= 85) return "A";
    if (p >= 70) return "B";
    if (p >= 55) return "C";
    return "D";
}

void inputSubjectMarks(struct Student *s) {
    for (int i = 0; i < SUBJECTS; i++) {
        do {
            printf("Enter marks for subject %d (0-%d): ", i + 1, SUBJECT_TOTAL);
            s->marks[i] = readFloat();
        } while (s->marks[i] < 0 || s->marks[i] > SUBJECT_TOTAL);
    }
}

void inputAttendance(struct Student *s) {
    do {
        printf("Total classes held: ");
        s->totalClasses = readInt();
    } while (s->totalClasses < 0);
    do {
        printf("Classes attended: ");
        s->attended = readInt();
    } while (s->attended < 0 || s->attended > s->totalClasses);
}

void addStudent() {
    if (count >= MAX) {
        printf("Student list is full!\n");
        return;
    }
    struct Student s;
    memset(&s, 0, sizeof(s));
    for (int i = 0; i < MAX_ASSIGN; i++) s.assignment[i] = -1;

    printf("Roll No (e.g. BSE-26F-660): ");
    readRoll(s.roll);
    if (strlen(s.roll) == 0) {
        printf("Roll No cannot be empty!\n");
        return;
    }
    if (findStudent(s.roll) != -1) {
        printf("This Roll No already exists!\n");
        return;
    }

    printf("Name: ");
    readText(s.name, sizeof(s.name));

    inputSubjectMarks(&s);
    inputAttendance(&s);
    clearBuffer();

    list[count++] = s;
    saveData();
    printf("\nStudent added successfully!\n");
}

void displayStudents() {
    if (count == 0) {
        printf("No students found.\n");
        return;
    }
    printf("\n%-15s %-26s %-8s %-7s %-6s %-7s %-6s\n",
           "Roll", "Name", "Total", "Percent", "Grade", "Result", "Att%");
    printf("-------------------------------------------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("%-15s %-26s %-8.1f %-7.2f %-6s %-7s %-6.1f\n",
               list[i].roll, list[i].name, getTotalMarks(list[i]),
               getPercentage(list[i]), getGrade(list[i]),
               getResult(list[i]), getAttendance(list[i]));
    }
    printf("\nTotal Students: %d\n", count);
}

void searchStudent() {
    int i = askForStudent();
    if (i == -1) return;

    struct Student s = list[i];
    printf("\n-----------------------------------\n");
    printf("Roll No      : %s\n", s.roll);
    printf("Name         : %s\n", s.name);
    printf("Subject Marks: %.1f | %.1f | %.1f\n", s.marks[0], s.marks[1], s.marks[2]);
    printf("Assignments  : %d submitted\n", countAssignments(s));
    printf("Attendance   : %d / %d (%.1f%%)\n", s.attended, s.totalClasses, getAttendance(s));
    printf("Result       : %s\n", getResult(s));
    printf("-----------------------------------\n");
}

void updateStudent() {
    int i = askForStudent();
    if (i == -1) return;

    printf("\n1. Change Roll No\n");
    printf("2. Change Name\n");
    printf("3. Change Subject Marks\n");
    printf("4. Change Attendance\n");
    printf("5. Change an Assignment's Marks\n");
    printf("Choice: ");
    int choice = readInt();
    clearBuffer();

    if (choice == 1) {
        char newRoll[20];
        printf("New Roll No: ");
        readRoll(newRoll);
        if (strlen(newRoll) == 0) {
            printf("Roll No cannot be empty!\n");
            return;
        }
        if (findStudent(newRoll) != -1) {
            printf("This Roll No already exists!\n");
            return;
        }
        strcpy(list[i].roll, newRoll);
    } else if (choice == 2) {
        printf("New Name: ");
        readText(list[i].name, sizeof(list[i].name));
    } else if (choice == 3) {
        inputSubjectMarks(&list[i]);
        clearBuffer();
    } else if (choice == 4) {
        inputAttendance(&list[i]);
        clearBuffer();
    } else if (choice == 5) {
        int n;
        do {
            printf("Assignment number (1-%d): ", MAX_ASSIGN);
            n = readInt();
        } while (n < 1 || n > MAX_ASSIGN);
        float m;
        do {
            printf("New marks (0-%d): ", ASSIGN_TOTAL);
            m = readFloat();
        } while (m < 0 || m > ASSIGN_TOTAL);
        list[i].assignment[n - 1] = m;
        clearBuffer();
    } else {
        printf("Invalid choice!\n");
        return;
    }
    saveData();
    printf("Student updated successfully!\n");
}

void deleteStudent() {
    int i = askForStudent();
    if (i == -1) return;

    for (int j = i; j < count - 1; j++) list[j] = list[j + 1];
    count--;
    saveData();
    printf("Student deleted successfully!\n");
}

void addAssignment() {
    int i = askForStudent();
    if (i == -1) return;

    int slot = -1;
    for (int k = 0; k < MAX_ASSIGN; k++) {
        if (list[i].assignment[k] < 0) {
            slot = k;
            break;
        }
    }
    if (slot == -1) {
        printf("All %d assignments are already added!\n", MAX_ASSIGN);
        return;
    }
    float m;
    do {
        printf("Marks for assignment %d (0-%d): ", slot + 1, ASSIGN_TOTAL);
        m = readFloat();
    } while (m < 0 || m > ASSIGN_TOTAL);
    clearBuffer();

    list[i].assignment[slot] = m;
    saveData();
    printf("Assignment added successfully!\n");
}

void calculateMarks() {
    int i = askForStudent();
    if (i == -1) return;

    struct Student s = list[i];
    printf("\nStudent         : %s (%s)\n", s.name, s.roll);
    printf("Subject Marks   : %.1f / %d\n", getSubjectTotal(s), SUBJECTS * SUBJECT_TOTAL);
    printf("Assignment Marks: %.1f / %d\n", getAssignmentTotal(s), MAX_ASSIGN * ASSIGN_TOTAL);
    printf("Total Marks     : %.1f / %.0f\n", getTotalMarks(s), getMaxMarks());
}

void calculatePercentage() {
    int i = askForStudent();
    if (i == -1) return;

    printf("\nStudent    : %s (%s)\n", list[i].name, list[i].roll);
    printf("Percentage : %.2f%%\n", getPercentage(list[i]));
}

void generateResult() {
    int i = askForStudent();
    if (i == -1) return;

    struct Student s = list[i];
    printf("\n=====================================\n");
    printf("           RESULT CARD\n");
    printf("=====================================\n");
    printf("Roll No      : %s\n", s.roll);
    printf("Name         : %s\n", s.name);
    printf("-------------------------------------\n");
    for (int k = 0; k < SUBJECTS; k++)
        printf("Subject %d    : %.1f / %d  (%s)\n", k + 1, s.marks[k], SUBJECT_TOTAL,
               s.marks[k] >= PASS_PERCENT ? "Pass" : "Fail");
    for (int k = 0; k < MAX_ASSIGN; k++) {
        if (s.assignment[k] >= 0)
            printf("Assignment %d : %.1f / %d\n", k + 1, s.assignment[k], ASSIGN_TOTAL);
    }
    printf("-------------------------------------\n");
    printf("Total Marks  : %.1f / %.0f\n", getTotalMarks(s), getMaxMarks());
    printf("Percentage   : %.2f%%\n", getPercentage(s));
    printf("Grade        : %s\n", getGrade(s));
    printf("Attendance   : %d / %d (%.1f%%)\n", s.attended, s.totalClasses, getAttendance(s));
    if (getAttendance(s) < MIN_ATTENDANCE)
        printf("Warning      : Attendance is below %.0f%%!\n", MIN_ATTENDANCE);
    printf("-------------------------------------\n");
    printf("FINAL RESULT : %s\n", getResult(s));
    printf("=====================================\n");
}

static void sendAll(SOCKET c, const char *d, int n) {
    while (n > 0) {
        int k = send(c, d, n, 0);
        if (k <= 0) return;
        d += k;
        n -= k;
    }
}

static void respond(SOCKET c, int code, const char *type, const char *body, int len) {
    char h[400];
    const char *st = code == 200 ? "OK" : code == 201 ? "Created" : code == 400 ? "Bad Request" :
                     code == 404 ? "Not Found" : code == 409 ? "Conflict" : "Error";
    int n = sprintf(h, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %d\r\n"
                       "Access-Control-Allow-Origin: *\r\n"
                       "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
                       "Access-Control-Allow-Headers: Content-Type\r\n"
                       "Cache-Control: no-store\r\nConnection: close\r\n\r\n", code, st, type, len);
    sendAll(c, h, n);
    if (len > 0) sendAll(c, body, len);
}

static void respondJson(SOCKET c, int code, const char *body) {
    respond(c, code, "application/json; charset=utf-8", body, (int)strlen(body));
}

static void respondError(SOCKET c, int code, const char *msg) {
    char b[200];
    sprintf(b, "{\"error\":\"%s\"}", msg);
    respondJson(c, code, b);
}

static void jsonEscape(const char *s, char *o, int size) {
    int j = 0;
    for (int i = 0; s[i] && j < size - 3; i++) {
        unsigned char ch = (unsigned char)s[i];
        if (ch == '"' || ch == '\\') {
            o[j++] = '\\';
            o[j++] = (char)ch;
        } else if (ch < 32) {
            o[j++] = ' ';
        } else {
            o[j++] = (char)ch;
        }
    }
    o[j] = '\0';
}

static int studentJson(const struct Student *s, char *out) {
    char r[100], n[160];
    jsonEscape(s->roll, r, sizeof(r));
    jsonEscape(s->name, n, sizeof(n));
    int k = sprintf(out, "{\"roll\":\"%s\",\"name\":\"%s\",\"marks\":[%.2f,%.2f,%.2f],\"asg\":[",
                    r, n, s->marks[0], s->marks[1], s->marks[2]);
    for (int i = 0; i < MAX_ASSIGN; i++) {
        if (s->assignment[i] < 0) k += sprintf(out + k, "%snull", i ? "," : "");
        else k += sprintf(out + k, "%s%.2f", i ? "," : "", s->assignment[i]);
    }
    k += sprintf(out + k, "],\"tc\":%d,\"at\":%d}", s->totalClasses, s->attended);
    return k;
}

static const char* findKey(const char *b, const char *key) {
    char pat[40];
    sprintf(pat, "\"%s\"", key);
    const char *p = strstr(b, pat);
    if (!p) return NULL;
    p += strlen(pat);
    while (*p == ' ' || *p == ':' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static int jsonStr(const char *b, const char *key, char *out, int size) {
    const char *p = findKey(b, key);
    if (!p || *p != '"') return 0;
    p++;
    int j = 0;
    while (*p && *p != '"' && j < size - 1) {
        if (*p == '\\' && p[1]) p++;
        out[j++] = *p++;
    }
    out[j] = '\0';
    return 1;
}

static int jsonNum(const char *b, const char *key, float *v) {
    const char *p = findKey(b, key);
    if (!p) return 0;
    char *e;
    *v = (float)strtod(p, &e);
    return e != p;
}

static int jsonArr(const char *b, const char *key, float *vals, int n) {
    const char *p = findKey(b, key);
    if (!p || *p != '[') return 0;
    p++;
    for (int i = 0; i < n; i++) {
        while (*p == ' ') p++;
        if (strncmp(p, "null", 4) == 0) {
            vals[i] = -1;
            p += 4;
        } else if (*p == ']' || *p == '\0') {
            vals[i] = -1;
        } else {
            char *e;
            vals[i] = (float)strtod(p, &e);
            if (e == p) return 0;
            p = e;
        }
        while (*p == ' ') p++;
        if (*p == ',') p++;
    }
    return 1;
}

static const char* parseStudent(const char *body, struct Student *s) {
    char raw[60];
    float m[SUBJECTS], a[MAX_ASSIGN], tc, at;
    memset(s, 0, sizeof(*s));
    if (!jsonStr(body, "roll", raw, sizeof(raw))) return "Roll No is required";
    int j = 0;
    for (int i = 0; raw[i] && j < (int)sizeof(s->roll) - 1; i++) {
        unsigned char ch = (unsigned char)toupper((unsigned char)raw[i]);
        if (isalnum(ch) || ch == '-' || ch == '_' || ch == '.') s->roll[j++] = (char)ch;
    }
    s->roll[j] = '\0';
    if (!jsonStr(body, "name", s->name, sizeof(s->name))) return "Name is required";
    if (s->roll[0] == '\0' || s->name[0] == '\0') return "Roll No and Name are required";
    if (!jsonArr(body, "marks", m, SUBJECTS)) return "Subject marks are required";
    for (int i = 0; i < SUBJECTS; i++) {
        if (m[i] < 0 || m[i] > SUBJECT_TOTAL) return "Subject marks must be between 0 and 100";
        s->marks[i] = m[i];
    }
    for (int i = 0; i < MAX_ASSIGN; i++) a[i] = -1;
    jsonArr(body, "asg", a, MAX_ASSIGN);
    for (int i = 0; i < MAX_ASSIGN; i++) {
        if (a[i] > ASSIGN_TOTAL) return "Assignment marks must be between 0 and 10";
        s->assignment[i] = a[i] < 0 ? -1 : a[i];
    }
    if (!jsonNum(body, "tc", &tc) || !jsonNum(body, "at", &at)) return "Attendance is required";
    if (tc < 0 || at < 0 || at > tc) return "Attended classes cannot be more than total classes";
    s->totalClasses = (int)tc;
    s->attended = (int)at;
    return NULL;
}

static void queryRoll(const char *path, char *out, int size) {
    out[0] = '\0';
    const char *p = strstr(path, "roll=");
    if (!p) return;
    p += 5;
    int j = 0;
    while (*p && *p != '&' && j < size - 1) {
        if (*p == '%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
            char h[3] = {p[1], p[2], 0};
            out[j++] = (char)strtol(h, NULL, 16);
            p += 3;
        } else {
            out[j++] = *p == '+' ? ' ' : *p;
            p++;
        }
    }
    out[j] = '\0';
    for (int i = 0; out[i]; i++) out[i] = (char)toupper((unsigned char)out[i]);
}

static void servePage(SOCKET c) {
    FILE *fp = fopen("educore_portal.html", "rb");
    if (!fp) {
        const char *m = "educore_portal.html was not found. Keep it in the same folder as this program.";
        respond(c, 404, "text/plain; charset=utf-8", m, (int)strlen(m));
        return;
    }
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *buf = (char*)malloc(n + 1);
    if (buf && fread(buf, 1, n, fp) == (size_t)n) respond(c, 200, "text/html; charset=utf-8", buf, (int)n);
    else respondError(c, 500, "Could not read page");
    free(buf);
    fclose(fp);
}

static void handleApi(SOCKET c, const char *method, const char *path, const char *body) {
    char roll[40];
    queryRoll(path, roll, sizeof(roll));

    if (strcmp(method, "GET") == 0) {
        char *out = (char*)malloc((size_t)(count + 1) * 700 + 100);
        if (!out) {
            respondError(c, 500, "Out of memory");
            return;
        }
        int k = sprintf(out, "[");
        int first = 1;
        for (int i = 0; i < count; i++) {
            if (roll[0] && strcmp(list[i].roll, roll) != 0) continue;
            if (!first) out[k++] = ',';
            k += studentJson(&list[i], out + k);
            first = 0;
        }
        strcpy(out + k, "]");
        respondJson(c, 200, out);
        free(out);
        return;
    }

    if (strcmp(method, "POST") == 0) {
        struct Student s;
        const char *err = parseStudent(body, &s);
        if (err) { respondError(c, 400, err); return; }
        if (findStudent(s.roll) != -1) { respondError(c, 409, "This Roll No already exists"); return; }
        if (count >= MAX) { respondError(c, 400, "Student list is full"); return; }
        list[count++] = s;
        saveData();
        printf("[web] Added %s\n", s.roll);
        char out[800];
        studentJson(&s, out);
        respondJson(c, 201, out);
        return;
    }

    if (strcmp(method, "PUT") == 0) {
        int i = findStudent(roll);
        if (i == -1) { respondError(c, 404, "Student not found"); return; }
        struct Student s;
        const char *err = parseStudent(body, &s);
        if (err) { respondError(c, 400, err); return; }
        if (strcmp(s.roll, roll) != 0 && findStudent(s.roll) != -1) {
            respondError(c, 409, "This Roll No already exists");
            return;
        }
        list[i] = s;
        saveData();
        printf("[web] Updated %s\n", roll);
        char out[800];
        studentJson(&s, out);
        respondJson(c, 200, out);
        return;
    }

    if (strcmp(method, "DELETE") == 0) {
        int i = findStudent(roll);
        if (i == -1) { respondError(c, 404, "Student not found"); return; }
        for (int j = i; j < count - 1; j++) list[j] = list[j + 1];
        count--;
        saveData();
        printf("[web] Deleted %s\n", roll);
        respondJson(c, 200, "{\"ok\":true}");
        return;
    }

    respondError(c, 404, "Unknown request");
}

static void handleClient(SOCKET c) {
    static char buf[BUFSZ];
    int total = 0, need = 0, hdrEnd = -1;
    while (total < BUFSZ - 1) {
        int k = recv(c, buf + total, BUFSZ - 1 - total, 0);
        if (k <= 0) break;
        total += k;
        buf[total] = '\0';
        char *he = strstr(buf, "\r\n\r\n");
        if (he) {
            if (hdrEnd < 0) {
                hdrEnd = (int)(he - buf) + 4;
                char *cl = strstr(buf, "Content-Length:");
                if (!cl) cl = strstr(buf, "content-length:");
                if (cl) need = atoi(cl + 15);
            }
            if (total >= hdrEnd + need) break;
        }
    }
    if (hdrEnd < 0) return;

    char method[10], path[600];
    if (sscanf(buf, "%9s %599s", method, path) != 2) return;
    const char *body = buf + hdrEnd;

    if (strcmp(method, "OPTIONS") == 0) {
        respond(c, 200, "text/plain", "", 0);
    } else if (strncmp(path, "/api/ping", 9) == 0) {
        respondJson(c, 200, "{\"ok\":true,\"backend\":\"C\"}");
    } else if (strncmp(path, "/api/students", 13) == 0) {
        handleApi(c, method, path, body);
    } else if (strcmp(method, "GET") == 0 &&
               (strcmp(path, "/") == 0 || strncmp(path, "/index.html", 11) == 0 ||
                strncmp(path, "/educore_portal.html", 20) == 0)) {
        servePage(c);
    } else {
        respondError(c, 404, "Not found");
    }
}

void startServer() {
#ifdef _WIN32
    WSADATA w;
    if (WSAStartup(MAKEWORD(2, 2), &w) != 0) {
        printf("Could not start Winsock.\n");
        return;
    }
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons(PORT);
    if (bind(s, (struct sockaddr*)&a, sizeof(a)) < 0 || listen(s, 8) < 0) {
        printf("Could not start the server on port %d (is it already running?).\n", PORT);
        CLOSESOCK(s);
        return;
    }
    printf("\nWeb server is running.\n");
    printf("Open this in your browser: http://localhost:%d\n", PORT);
    printf("Press Ctrl+C to stop.\n\n");
    for (;;) {
        SOCKET c = accept(s, NULL, NULL);
        if (c == INVALID_SOCKET) continue;
        handleClient(c);
        CLOSESOCK(c);
    }
}

int main() {
    int choice;
    loadData();

    do {
        printf("\n===== STUDENT MANAGEMENT SYSTEM =====\n");
        printf("1. Add Student\n");
        printf("2. Display All Students\n");
        printf("3. Search Student\n");
        printf("4. Update Student\n");
        printf("5. Delete Student\n");
        printf("6. Add Assignment\n");
        printf("7. Calculate Marks\n");
        printf("8. Calculate Percentage\n");
        printf("9. Generate Result\n");
        printf("10. Start Web Server (connect Portal)\n");
        printf("0. Exit\n");
        printf("Choice: ");
        choice = readInt();
        clearBuffer();

        switch (choice) {
            case 1: addStudent(); break;
            case 2: displayStudents(); break;
            case 3: searchStudent(); break;
            case 4: updateStudent(); break;
            case 5: deleteStudent(); break;
            case 6: addAssignment(); break;
            case 7: calculateMarks(); break;
            case 8: calculatePercentage(); break;
            case 9: generateResult(); break;
            case 10: startServer(); break;
            case 0: printf("Goodbye!\n"); break;
            default: printf("Invalid choice, please try again.\n");
        }
    } while (choice != 0);

    return 0;
}
