
#include <stddef.h>
#include "user.h"
#include "file.h"

#define BIN "/"
#define NARGS 15
struct cmd {
    int argc; // does not include first argument (executable name)
    char *out; // stdout redirection
    int append; // append or overwrite
    char *in; // stdin redirection
    char *command[1+NARGS+1]; // (path) (args) (NULL)
};
#define ADD_ARG(cmd, s) (cmd->command[(cmd->argc++)+1] = s)

unsigned int cmdexec(struct cmd *cmd);
unsigned int nativeexec(struct cmd *cmd);
void intro();
void colors();
void prompt();

char special[] = "\"<>";

// === Parser ===
// is this way overkill? yes. but i wanted to write a parser in C because it's fun(ny)
#define P_DONE(s) (*s == '\0')
#define P_DIDFAIL(s) (s == NULL)
#define P_FAIL {return NULL;}
void    p_spaces(char *st, char **cont); // basically st = start, cont is set to the start of the rest of the string
char *  p_executable(char *st, char **cont);
char *  p_path(char *st, char **cont);
int     p_refuse(char st, const char *sp);
void    p_lexeme(char *st, char **cont);
int     p_arg(char *st, char **cont, struct cmd *cmd);
int     p_args(char *st, char **cont, struct cmd *cmd);
char *  p_string(char *st, char **cont);

int main(void) {

    struct cmd command;
    char buf[128];

    intro();

    while (1) {
        memset(&command, '\0', sizeof(struct cmd));
        prompt();
        gets(buf, sizeof(buf));
        if (*buf == '\0') continue;
        unsigned int n = strlen(buf);
        char *cont = buf;

        // === Parse command ===
        p_spaces(cont, &cont);
        if (P_DONE(cont)) continue; // empty string

        command.command[0] = p_executable(cont, &cont);
        if (P_DIDFAIL(command.command[0])) continue;
        if (P_DONE(cont)) { // no arguments
            cmdexec(&command);
            continue;
        }

        if (!p_args(cont, &cont, &command)) continue;

        // === Execute ===
        cmdexec(&command);
    }
}

// Commands not associated with a program, executed here
unsigned int nativeexec(struct cmd *cmd) {
    char *cmdname = cmd->command[0];
    if (strcmp(cmdname, "clear") == 0) {
        if (cmd->argc != 0) goto unrecognized;
        termctl(TTY_CLEAR);
        return 0;
    }

    if (strcmp(cmdname, "exit") == 0) {
        if (cmd->argc != 0) goto unrecognized;
        exit(0);
        return 0;
    }

    if (strcmp(cmdname, "yeast") == 0) {
        if (cmd->argc != 0) goto unrecognized;
        printf(ANSI_COLOR_YELLOW KERNEL_NAME ANSI_COLOR_RESET " kernel " KERNEL_VERS " by paul clavaud\n\r");
        return 0;
    }

    if (strcmp(cmdname, "panic") == 0) {
        if (cmd->argc != 0) goto unrecognized;
        *(int *)1 = 1;
        return 0;
    }

    if (strcmp(cmdname, "colors") == 0) {
        if (cmd->argc != 0) goto unrecognized;
        colors();
        return 0;
    }

    if (strcmp(cmdname, "cd") == 0) {
        if (cmd->argc != 1) goto unrecognized;
        if (chdir(cmd->command[1]) == -1) return 1;
        return 0;
    }

    if (strcmp(cmdname, "cwd") == 0) {
        if (cmd->argc != 0) goto unrecognized;
        char buf[128];
        getcwd(buf);
        printf("%s\n\r", buf);
        return 0;
    }

    if (strcmp(cmdname, "test") == 0) {
        for (int i = 0; i < cmd->argc; i++) {
            printf("%s\n", cmd->command[i+1]);
        }
        return 0;
    }

    return -1;
    unrecognized:
    printf("unrecognized command\n\r");
    return 1;
}

unsigned int cmdexec(struct cmd *cmd) {
    char *cmdname = cmd->command[0];
    unsigned int x = nativeexec(cmd);
    if (x != -1) return x;

    char path[128] = BIN;
    memcpy(path+strlen(BIN), cmdname, strlen(cmdname));

    int pid = fork();
    if (pid == 0) {
        // In case of redirection, close file descriptors and reopen as file
        if (cmd->out) {
            close(stdout);
            if (cmd->append) {
                open(cmd->out, O_CREAT | O_WRONLY | O_APPEND);
            } else {
                open(cmd->out, O_CREAT | O_WRONLY | O_TRUNC);
            }
        }
        if (cmd->in) {
            close(stdin);
            if (open(cmd->in, O_RDONLY) == -1) {
                fprintf(stderr, "sh: file %s could not be opened\n", cmd->in);
                exit(1);
            }
        }

        exec(path, cmd->command);
        exit(1);
        return 0;
    }

    unsigned int status;
    wait(&status);
    return status;
}

// Parse 0 or more spaces
void p_spaces(char *st, char **cont) {
    char *s = st;
    while (*s == ' ') {
        *s++ = '\0';
    }
   *cont = s;
}

// Parse an executable name, return its name
char *p_executable(char *st, char **cont) {
    char *ret = p_path(st, cont);
    if (P_DIDFAIL(ret)) P_FAIL;
    return ret;
}

// Parse a path, return the start
char *p_path(char *st, char **cont) {
    int ok = p_refuse(*st, special);
    p_lexeme(st, cont);
    if (!ok) {
        fprintf(stderr, "sh: could not parse path %s\n", st);
        P_FAIL;
    }
    return st;
}

// Check if the character at st is in sp
int p_refuse(char st, const char *sp) {
    while (*sp != '\0') {
        if (st == *sp) return 0;
        sp++;
    }
    return 1;
}

// Parse a lexeme and trims final spaces
void p_lexeme(char *st, char **cont) {
    char *s = st;
    while (*s != ' ' && *s != '\0') s++;
    p_spaces(s, cont);
}

// Parse an argument
int p_arg(char *st, char **cont, struct cmd *cmd) {
    if (*st == '"' || *st == '\'') {
        char *a = p_string(st, cont);
        if (P_DIDFAIL(a)) return 0;
        ADD_ARG(cmd, a);
        return 1;
    }

    p_lexeme(st, cont);

    if (strcmp(st, "<") == 0) {
        char *v = p_path(*cont, cont);
        if (P_DIDFAIL(v)) return 0;
        cmd->in = v;
        return 1;
    }
    if (strcmp(st, ">") == 0) {
        char *v = p_path(*cont, cont);
        if (P_DIDFAIL(v)) return 0;
        cmd->out = v;
        cmd->append = 0;
        return 1;
    }
    if (strcmp(st, ">>") == 0) {
        char *v = p_path(*cont, cont);
        if (P_DIDFAIL(v)) return 0;
        cmd->out = v;
        cmd->append = 1;
        return 1;
    }

    if (cmd->argc > NARGS) {
        fprintf(stderr, "sh: too many arguments, aborting\n");
        return 0;
    }

    ADD_ARG(cmd, st);
    return 1;
}

// Parse everything after the executable
int p_args(char *st, char **cont, struct cmd *cmd) {
    *cont = st;
    do {
        int res = p_arg(*cont, cont, cmd);
        if (!res) return 0;
    } while (!P_DONE(*cont));
    return 1;
}

// Parses between two like quotes, returning string with quotes stripped
char *p_string(char *st, char **cont) {
    if (*st != '"' && *st != '\'') {
        printf("p_string: bad string\n");
        P_FAIL;
    }
    char delim = *st;

    char *ret = ++st;
    while (*st != delim) {
        st++;
    }

    *st = ' ';
    p_spaces(st, cont);
    return ret;
}

void intro() {
    printf("\n\r" ANSI_BG_YELLOW ANSI_COLOR_BLACK);
    for (int i = 0; i < 31; i++) {
        printf(" ");
    }
    printf(ANSI_COLOR_BRIGHT_WHITE ANSI_BG_BLACK);
    printf(" welcome to " ANSI_COLOR_YELLOW "yeast ");
    printf(ANSI_COLOR_BLACK ANSI_BG_YELLOW);
    for (int i = 49; i < VGA_WIDTH; i++) {
        printf(" ");
    }
    printf(ANSI_COLOR_RESET "\n\r");
}

void colors() {
    printf("The ANSI color spectrum:\n\r");
    printf(ANSI_COLOR_BLACK "Black" ANSI_COLOR_RED "Red" ANSI_COLOR_GREEN "Green" ANSI_COLOR_YELLOW "Yellow" );
    printf(ANSI_COLOR_BLUE "Blue" ANSI_COLOR_MAGENTA "Magenta" ANSI_COLOR_CYAN "Cyan" ANSI_COLOR_WHITE "White\n\r" );
    printf(ANSI_COLOR_BRIGHT_BLACK "BrightBlack" ANSI_COLOR_BRIGHT_RED "BrightRed" ANSI_COLOR_BRIGHT_GREEN "BrightGreen" ANSI_COLOR_BRIGHT_YELLOW "BrightYellow\n\r" );
    printf(ANSI_COLOR_BRIGHT_BLUE "BrightBlue" ANSI_COLOR_BRIGHT_MAGENTA "BrightMagenta" ANSI_COLOR_BRIGHT_CYAN "BrightCyan" ANSI_COLOR_BRIGHT_WHITE "BrightWhite\n\r" );
    printf(ANSI_COLOR_BLACK);

    printf(ANSI_BG_BLACK "Black" ANSI_BG_RED "Red" ANSI_BG_GREEN "Green" ANSI_BG_YELLOW "Yellow" );
    printf(ANSI_BG_BLUE "Blue" ANSI_BG_MAGENTA "Magenta" ANSI_BG_CYAN "Cyan" ANSI_BG_WHITE "White\n\r" );
    printf(ANSI_BG_BRIGHT_BLACK "BrightBlack" ANSI_BG_BRIGHT_RED "BrightRed" ANSI_BG_BRIGHT_GREEN "BrightGreen" ANSI_BG_BRIGHT_YELLOW "BrightYellow\n\r" );
    printf(ANSI_BG_BRIGHT_BLUE "BrightBlue" ANSI_BG_BRIGHT_MAGENTA "BrightMagenta" ANSI_BG_BRIGHT_CYAN "BrightCyan" ANSI_BG_BRIGHT_WHITE "BrightWhite\n\r" );

    printf(ANSI_COLOR_RESET);
}

void prompt() {
    printf("%% ");
}