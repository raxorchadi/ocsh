
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <signal.h>
#include <errno.h>



enum command
{
    QUIT,
    GO,
    PATH,
    LIST,
    SAY,
    INFO,
    PAST,
    SHOW,
    COPY,
    MOVE,
    DEL,
    NEWDIR,
    NEWFILE,
    CLEAN,
    UNKNOWN
};
enum command parse_command(const char *input)
{
    if (strcmp(input, "quit") == 0)
    {
        return QUIT;
    }
    else if (strcmp(input, "go") == 0)
    {
        return GO;
    }
    else if (strcmp(input, "path") == 0)
    {
        return PATH;
    }
    else if (strcmp(input, "list") == 0)
    {
        return LIST;
    }
    else if (strcmp(input, "say") == 0)
    {
        return SAY;
    }
    else if (strcmp(input, "info") == 0)
    {
        return INFO;
    }
    else if (strcmp(input, "past") == 0)
    {
        return PAST;
    }
    else if (strcmp(input, "show") == 0)
    {
        return SHOW;
    }
    else if (strcmp(input, "copy") == 0)
    {
        return COPY;
    }
    else if (strcmp(input, "move") == 0)
    {
        return MOVE;
    }
    else if (strcmp(input, "del") == 0)
    {
        return DEL;
    }
    else if (strcmp(input, "newdir") == 0)
    {
        return NEWDIR;
    }
    else if (strcmp(input, "newfile") == 0)
    {
        return NEWFILE;
    }
    else if (strcmp(input, "clean") == 0)
    {
        return CLEAN;
    }
    else
    {
        return UNKNOWN;
    }
}


#define MAX_HISTORY 100
#define MAX_COMMAND_LENGTH 100

char history[MAX_HISTORY][MAX_COMMAND_LENGTH];
int history_count = 0;

void clean_screen()
{
    printf("\033[2J\033[H");
}

int get_terminal_width()
{
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    return w.ws_col;
}

void print_separator_line()
{
    int width = get_terminal_width();
    for (int i = 0; i < width; i++)
    {
        putchar('-');
    }
    putchar('\n');
}

void print_centered(const char *text)
{
    int width = get_terminal_width();
    int text_length = strlen(text);
    int padding = (width - text_length) / 2;

    for (int i = 0; i < padding; i++)
    {
        putchar(' ');
    }
    printf("\033[1;31m%s\033[0m\n", text);
}

// Built-in command implementations


    void go(const char *path)
    {
        if (chdir(path) == -1)
        {
            perror("error");
        }
    }

    void quit(void)
    {
        printf("Exiting the shell. Goodbye!\n");
        exit(0);

    }

    void path(void)
    {
        char cwd[PATH_MAX];
        if (getcwd(cwd, sizeof(cwd)) != NULL)
        {
            printf("%s\n", cwd);
        }
        else
        {
            perror("error");
        }
    }

    void say(const char *message)
    {
        printf("%s\n", message);
    }

    void info(void)
    {
        printf("Available commands:\n");
        printf("  go <path>      - Change the current directory to <path>\n");
        printf("  path           - Display the current working directory\n");
        printf("  list           - List files in the current directory\n");
        printf("\t list -l        - List files in the current directory in a long format\n");
        printf("  copy           - copy a file content into another file\n");
        printf("\t  copy -r          - copy a directory content into another directory (recursivement)\n");
        printf("  move           - move aka rename a file into another file");
        printf("\t  move -r        - move aka rename a directory into another directory (recursivement)");
        printf("  say <message>  - Print <message> to the console\n");
        printf("  quit           - Exit the shell\n");
    }

    
// Save command to history
    void save_history(const char *command)
    {
        if (history_count < MAX_HISTORY)
        {
            strcpy(history[history_count], command);
            history_count++;
        }
    }

    void past(void)
    {
        printf("Command History:\n");
        for (int i = 0; i < history_count; i++)
        {
            printf("%d: %s\n", i + 1, history[i]);
        }
    }
    



// Alias command implementations

    void list()
    {

        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {
            char *args[] = {"ls","--color=auto", NULL};
            execvp("ls", args);

            perror("execvp");
            exit(1);
        }
        else
        {
            wait(NULL);
        }
    }

    void list_long(void)
    {
        
        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {
            char *args[] = {"ls", "-l", "--color=auto", NULL};
            execvp("ls", args);

            perror("execvp");
            exit(1);
        }
        else
        {
            wait(NULL);
        }
    }

    void show(char *argument){
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {
            char *args[] = {"cat", argument, NULL};
            execvp("cat", args);

            perror("execvp");
            exit(1);
        }
        else
        {
            wait(NULL);
        }
    }

    void copy(char *source, char *destination, char *option){
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {

            if (option == NULL)
            {
                char *args[] = {"cp", source, destination, NULL};
                execvp("cp", args);
            }else if (strcmp(option, "-r") == 0)
            {
                char *args[] = {"cp", "-r", source, destination, NULL};
                execvp("cp", args);
            }
            else
            {
                printf("Invalid option for copy command. Use '-r' for recursive copy.\n");
                exit(1);
            }
            

            perror("execvp");
            exit(1);
        }
        else
        {
            wait(NULL);
        }
    }

    void move(char *source, char *destination, char *option){
            pid_t pid = fork();
            if (pid < 0)
            {
                perror("fork");
            }
            else if (pid == 0)
            {

                if (option == NULL)
                {
                    char *args[] = {"mv", source, destination, NULL};
                    execvp("mv", args);
                }else if (strcmp(option, "-f") == 0)
                {
                    char *args[] = {"mv", "-f", source, destination, NULL};
                    execvp("mv", args);
                }
                else
                {
                    say("Invalid option for move command. Use '-f' for force move.\n");
                    exit(1);
                }
                

                perror("execvp");
                exit(1);
            }
            else
            {
                wait(NULL);
            }
        }

    void del(char *target, char *option){
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {

            if (option == NULL)
            {
                char *args[] = {"rm", target, NULL};
                execvp("rm", args);
            }else if (strcmp(option, "-r") == 0)
            {
                char *args[] = {"rm", "-r", target, NULL};
                execvp("rm", args);
            }
            else
            {
                printf("Invalid option for del command. Use '-r' for recursive delete.\n");
                exit(1);
            }
            

            perror("execvp");
            exit(1);
        }
        else
        {
            wait(NULL);
        }
    }

    void newdir(char *directory){
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {
            char *args[] = {"mkdir", directory, NULL};
            execvp("mkdir", args);

            perror("execvp");
            exit(1);
        }
        else
        {
            wait(NULL);
        }
    }
    
    void newfile(char *filename){
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {
            char *args[] = {"touch", filename, NULL};
            execvp("touch", args);

            perror("execvp");
            exit(1);
        }
        else
        {
            wait(NULL);
        }
    }

    int handle_rediriction(const char *fileName, char *type)
    {
        int fd;

        if (fileName == NULL || type == NULL) 
        {
            fprintf(stderr, "Please provide a file name and redirection type.\n");
            return -1;
        }

        if (strcmp(type, ">") == 0)
        {
            /* Open/truncate the destination, then make it the current process's stdout. */
            fd = open(fileName, O_WRONLY | O_CREAT | O_TRUNC, 0644);

            if(fd == -1)
            {
                perror("open");
                return -1;
            }
            if (dup2(fd, STDOUT_FILENO) == -1)
            {
                perror("dup2");
                close(fd);
                return -1;
            }
        }
        else if (strcmp(type, ">>") == 0)
        {
            /* Append mode keeps existing contents while redirecting stdout to the file. */
            fd = open(fileName, O_WRONLY | O_CREAT | O_APPEND, 0644);

            if(fd == -1)
            {
                perror("open");
                return -1;
            }
            if (dup2(fd, STDOUT_FILENO) == -1)
            {
                perror("dup2");
                close(fd);
                return -1;
            }
        }
        else if(strcmp(type, "<") == 0)
        {
            /* Input redirection is used by standalone commands, not pipeline output parsing. */
            fd = open(fileName, O_RDONLY);

            if(fd == -1)
            {
                perror("open");
                return -1;
            }
            if (dup2(fd, STDIN_FILENO) == -1)
            {
                perror("dup2");
                close(fd);
                return -1;
            }
        }
        else
        {
            fprintf(stderr, "Invalid redirection type. Use '>' for overwrite or '>>' for append and '<' for input.\n");
            return -1;
        }

        /* dup2 has installed fd as standard input/output, so the extra descriptor is no longer needed. */
        close(fd);
        return 0;
    } 

    void execute_external_command(char *cmd, char *option, 
                                 char *argument, char *redir_type,
                                 char *fileName, int background)
    {
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {
            signal(SIGINT, SIG_DFL); // Reset SIGINT to default behavior in child

            if (redir_type != NULL && fileName != NULL)
            {
                if(handle_rediriction(fileName, redir_type) == -1)
                    exit(1);
            }

            if (option != NULL && argument != NULL)
            {
                char *args[] = {cmd, option, argument, NULL};
                execvp(cmd, args);
            }
            else if (option != NULL)
            {
                char *args[] = {cmd, option, NULL};
                execvp(cmd, args);
            }
            else if (argument != NULL)
            {
                char *args[] = {cmd, argument, NULL};
                execvp(cmd, args);
            }
            else
            {
                char *args[] = {cmd, NULL};
                execvp(cmd, args);
            }

            fprintf(stderr, "%s: command not found\n", cmd);
            _exit(127);
        }
        else
        {
            if(!background){
                while(waitpid(pid, NULL, 0) == -1){
                    if(errno == EINTR)
                        continue;
                    
                    perror("waitpid");
                    break;
                }
            }
        }
    }
      
    /*
     * Translate OCSH's user-facing aliases to executable names for pipeline children.
     * Pipeline commands use execvp directly, so they cannot rely on the shell's built-in handlers.
     */
    static const char *translate_pipe_command(const char *cmd)
    {
        if (strcmp(cmd, "list") == 0)
            return "ls";
        if (strcmp(cmd, "show") == 0)
            return "cat";
        if (strcmp(cmd, "say") == 0)
            return "echo";
        if (strcmp(cmd, "path") == 0)
            return "pwd";
        if (strcmp(cmd, "go") == 0)
            return "cd";
        if (strcmp(cmd, "newdir") == 0)
            return "mkdir";
        if (strcmp(cmd, "newfile") == 0)
            return "touch";
        if (strcmp(cmd, "copy") == 0)
            return "cp";
        if (strcmp(cmd, "move") == 0)
            return "mv";
        if (strcmp(cmd, "del") == 0)
            return "rm";

        return cmd;
    }

    /*
     * Tokenize one pipeline stage into argv. On the final stage, remove a trailing
     * output-redirection operator and filename so neither is passed to execvp.
     * The caller owns the writable command buffer and supplies the redirection outputs.
     */
    static int split_pipe_command(char *command, char **args, size_t max_args,
                                  int is_last, char **redir_type, char **file_name)
    {
        size_t argc = 0;
        char *saveptr = NULL;
        char *token = strtok_r(command, " \t", &saveptr);

        while (token != NULL)
        {
            if (strcmp(token, ">") == 0 || strcmp(token, ">>") == 0)
            {
                /* Output redirection applies only to the last stage's stdout. */
                if (!is_last)
                {
                    fprintf(stderr, "Output redirection is only supported after the last pipeline command.\n");
                    return -1;
                }

                *redir_type = token;
                *file_name = strtok_r(NULL, " \t", &saveptr);
                if (*file_name == NULL || strtok_r(NULL, " \t", &saveptr) != NULL)
                {
                    fprintf(stderr, "Please provide exactly one filename after '%s'.\n", *redir_type);
                    return -1;
                }
                break;
            }

            /* Input redirection is intentionally not accepted inside pipelines. */
            if (strcmp(token, "<") == 0)
            {
                fprintf(stderr, "Input redirection is not supported inside pipelines.\n");
                return -1;
            }

            if (argc >= max_args - 1)
            {
                fprintf(stderr, "Too many arguments in pipe command.\n");
                return -1;
            }

            args[argc++] = token;
            token = strtok_r(NULL, " \t", &saveptr);
        }

        args[argc] = NULL;
        return (int)argc;
    }

    /* Wait for a specific child, retrying when a signal interrupts waitpid. */
    static void wait_for_pipe_child(pid_t pid)
    {
        while (waitpid(pid, NULL, 0) == -1)
        {
            if (errno == EINTR)
                continue;

            perror("waitpid");
            break;
        }
    }

    /*
     * Parse and run every command separated by "->". The parent creates all pipes
     * and children first; each child duplicates only its neighboring pipe ends,
     * then closes every original descriptor before replacing itself with execvp.
     */
    void execute_pipe(char *pipeline)
    {
        char *stages[MAX_COMMAND_LENGTH];
        char *args[MAX_COMMAND_LENGTH][MAX_COMMAND_LENGTH / 2 + 2];
        char *redir_type = NULL;
        char *file_name = NULL;
        int pipe_fds[MAX_COMMAND_LENGTH - 1][2];
        pid_t children[MAX_COMMAND_LENGTH];
        size_t stage_count = 0;
        size_t pipe_count = 0;
        size_t child_count = 0;
        char *stage = pipeline;
        char *separator; 
        int failed = 0;

        /* Split in place so every stage remains a writable slice of the input line. */
        while ((separator = strstr(stage, "->")) != NULL)
        {
            if (stage_count >= MAX_COMMAND_LENGTH - 1)
            {
                fprintf(stderr, "Too many commands in pipeline.\n");
                return;
            }

            *separator = '\0';
            stages[stage_count++] = stage;
            stage = separator + 2;
        }
        stages[stage_count++] = stage;

        /* Parse each stage before creating processes, so malformed input fails cleanly. */
        for (size_t i = 0; i < stage_count; i++)
        {
            if (split_pipe_command(stages[i], args[i],
                                   sizeof(args[i]) / sizeof(args[i][0]),
                                   i == stage_count - 1,
                                   &redir_type, &file_name) <= 0)
            {
                fprintf(stderr, "Please provide a command on both sides of '->'.\n");
                return;
            }
        }

        /* Each neighboring pair needs one pipe: its write end feeds the next stage. */
        pipe_count = stage_count - 1;
        for (size_t i = 0; i < pipe_count; i++)
        {
            if (pipe(pipe_fds[i]) == -1)
            {
                perror("pipe");
                for (size_t j = 0; j < i; j++)
                {
                    close(pipe_fds[j][0]);
                    close(pipe_fds[j][1]);
                }
                return;
            }
        }

        /* Fork every stage before waiting so producers and consumers run concurrently. */
        for (size_t i = 0; i < stage_count; i++)
        {
            pid_t pid = fork();

            if (pid == -1)
            {
                perror("fork");
                failed = 1;
                break;
            }

            if (pid == 0)
            {
                /* The first stage inherits shell stdin; later stages read their prior pipe. */
                if (i > 0 && dup2(pipe_fds[i - 1][0], STDIN_FILENO) == -1)
                {
                    perror("dup2");
                    for (size_t j = 0; j < pipe_count; j++)
                    {
                        close(pipe_fds[j][0]);
                        close(pipe_fds[j][1]);
                    }
                    _exit(EXIT_FAILURE);
                }

                /* Every non-final stage sends stdout to the next stage's input. */
                if (i < pipe_count && dup2(pipe_fds[i][1], STDOUT_FILENO) == -1)
                {
                    perror("dup2");
                    for (size_t j = 0; j < pipe_count; j++)
                    {
                        close(pipe_fds[j][0]);
                        close(pipe_fds[j][1]);
                    }
                    _exit(EXIT_FAILURE);
                }

                /* The last stage redirects its own stdout, leaving its pipe stdin intact. */
                if (i == stage_count - 1 && redir_type != NULL &&
                    handle_rediriction(file_name, redir_type) == -1)
                {
                    _exit(EXIT_FAILURE);
                }

                /* Close inherited originals; only stdin/stdout duplicates should remain open. */
                for (size_t j = 0; j < pipe_count; j++)
                {
                    close(pipe_fds[j][0]);
                    close(pipe_fds[j][1]);
                }

                /* Replace this child with the requested Linux command (or translated alias). */
                execvp(translate_pipe_command(args[i][0]), args[i]);
                perror("execvp");
                _exit(EXIT_FAILURE);
            }

            children[child_count++] = pid;
        }

        /* The parent does not use the pipes; closing them allows EOF to reach readers. */
        for (size_t i = 0; i < pipe_count; i++)
        {
            close(pipe_fds[i][0]);
            close(pipe_fds[i][1]);
        }

        /* Reap every child even after a later fork fails, keeping the shell process alive. */
        for (size_t i = 0; i < child_count; i++)
            wait_for_pipe_child(children[i]);

        (void)failed;
    }

    void sigint_handler(int signum)
    {
        (void)signum; // Unused parameter
        write(STDOUT_FILENO, "\n", 1); // Print a newline to move to the next line
        rl_on_new_line(); // Inform readline that we are on a new line
        rl_replace_line("", 0); // Clear the current input line
    }
    
    volatile sig_atomic_t child_finished = 0;

    void sigchld_handler(int signum){
        (void)signum;
        child_finished = 1;
    }
    
    void reap_finished_children(void){
        while(waitpid(-1, NULL, WNOHANG) > 0){

        }
    }

void manual_mode(void)
{
    char command[100];

    struct sigaction sa;
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART; // Restart interrupted system calls
    sigaction(SIGINT, &sa, NULL);

    struct sigaction sa_chld;
    sa_chld.sa_handler = sigchld_handler;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa_chld, NULL);


    clean_screen();

    print_separator_line();
    print_centered("Manual Mode");
    print_separator_line();

    while (1)
    {
        
        if(child_finished){
            child_finished = 0;
            reap_finished_children();
        }

        char *input = readline("\001\033[1;32m\002ocsh> \001\033[0m\002");

        if (input == NULL)
            break;

        if (strlen(input) > 0)
            add_history(input);

        strncpy(command, input, sizeof(command) - 1);
        command[sizeof(command) - 1] = '\0';

        free(input);

        command[strcspn(command, "\n")] = '\0';

        save_history(command);

        /* Handle pipelines before the single-command strtok parser can consume their arguments. */
        char *pipe_detection = strstr(command, "->");

        if (pipe_detection != NULL)
        {
            execute_pipe(command);
            continue;
        }
        
        // Handle background execution by checking for a trailing '&' and removing it from the command string.
        int background = 0;
        int len = strlen(command);

        // Remove trailing whitespace before checking for '&'
        while(len > 0 && (command[len - 1] == ' ' || command[len - 1] == '\t')){
            command[--len] = '\0';
        }

        // Check if the last character is '&' for background execution
        if(len > 0 && command[len - 1] == '&'){ 
            background = 1; 
            command[--len] = '\0';  // Remove the '&' from the command string
        }

        // tokenize command and extract command, option, argument, destination, redirection type, and file name
        char *cmd = strtok(command, " \t");
        char *option = NULL;
        char *argument = NULL;
        char *destination = NULL;
        char *redir_type = NULL;
        char *fileName = NULL;

        char *token = strtok(NULL, " \t");

        while (token != NULL)
        {
            if (strcmp(token, ">") == 0 ||
                strcmp(token, ">>") == 0 ||
                strcmp(token, "<") == 0)
            {
                redir_type = token;
                fileName = strtok(NULL, " \t");
                break;
            }

            if (token[0] == '-')
                option = token;

            else if(parse_command(cmd) == SAY 
                    || parse_command(cmd) == GO 
                    || parse_command(cmd) == SHOW 
                    || parse_command(cmd) == NEWDIR 
                    || parse_command(cmd) == NEWFILE){
            
                if (argument == NULL){
                    argument = token;
                }
                else{
                    char *temp = malloc(strlen(argument) + strlen(token) + 2);

                    if(temp != NULL){
                        sprintf(temp, "%s %s", argument, token);
                        argument = temp;
                    }
                }
            }
            
            else if (argument == NULL)
                argument = token;
            else
                destination = token;

            token = strtok(NULL, " \t");
        }

        // Empty input
        if (cmd == NULL)
        {
            continue;
        }

        int saved_stdout = -1;
        int saved_stdin = -1;

        if (redir_type != NULL)
        {
            if (fileName == NULL)
            {
                say("Please provide a filename for redirection.");
                continue;
            }

            if (strcmp(redir_type, "<") == 0)
            {
                saved_stdin = dup(STDIN_FILENO);

                if (saved_stdin == -1)
                {
                    perror("dup");
                    continue;
                }
            }else{
                saved_stdout = dup(STDOUT_FILENO);
                if (saved_stdout == -1)
                {
                    perror("dup");
                    continue;
                }
            }

            if (handle_rediriction(fileName, redir_type) == -1)
            {
                if (saved_stdout != -1)
                {
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(saved_stdout);
                }
                if (saved_stdin != -1)
                {
                    dup2(saved_stdin, STDIN_FILENO);
                    close(saved_stdin);
                }
                continue;
            }
        }

        // Return to main menu
        switch (parse_command(cmd))
        {
            case QUIT:
                return;

            case GO:
                if (argument != NULL)
                {
                    go(argument);
                }
                else
                {
                    say("Please provide a path.");
                }
                break;

            case PATH:
                path();
                break;

            case LIST:
                if (option != NULL && strcmp(option, "-l") == 0)
                {
                    list_long();
                }
                else if (option != NULL)
                {
                    printf("Invalid option for list command. Use '-l' for long format.\n");
                }
                else 
                {
                    list();
                }
                break;

            case SAY:
                if (argument != NULL)
                {
                    say(argument);
                }
                else
                {
                    say("Please provide a message to say.");
                }
                break;

            case INFO:
                info();
                break;

            case PAST:
                past();
                break;

            case SHOW:
                if (argument != NULL)
                {
                    show(argument);
                }
                else if(redir_type != NULL && strcmp(redir_type, "<") == 0)
                {
                    char buffer[1024];
                    ssize_t bytes;

                    while((bytes = read(STDIN_FILENO, buffer, sizeof(buffer))) > 0)
                    {
                        write(STDOUT_FILENO, buffer, bytes);
                    }

                }
                else
                {
                    say("Please provide a file to show.");
                }
                break;

            case COPY:
                printf("argument: %s, destination: %s\n", argument, destination);
                if (argument != NULL)
                {
                    if (destination != NULL)
                    {
                        copy(argument, destination, option);
                    }
                    else
                    {
                        say("Please provide a destination for the copy command.");
                    }
                }
                else
                {
                    say("Please provide a source file for the copy command.");
                }
                break;
            case MOVE:
                if (argument != NULL)
                {
                    if (destination != NULL)
                    {
                        move(argument, destination, option);
                    }
                    else
                    {
                        say("Please provide a destination for the move command.");
                    }
                }
                else
                {
                    say("Please provide a source file for the move command.");
                }
                break;
            case DEL:
                if (argument != NULL)
                {
                    del(argument, option);
                }
                else
                {
                    say("Please provide a target file or directory for the del command.");
                }
                break;
            case NEWDIR:
                if (argument != NULL)
                {
                    newdir(argument);
                }
                else
                {
                    say("Please provide a name for the new directory.");
                }
                break;
            case NEWFILE:
                if (argument != NULL)
                {
                    newfile(argument);
                }
                else
                {
                    say("Please provide a name for the new file.");
                }
                break;
            
            case CLEAN:
                clean_screen();
                break;
            
            default:
                execute_external_command(cmd, option, argument, NULL, NULL, background);
                break;

        
    }
        // Restore stdout
        if (saved_stdout != -1)
        {   
            fflush(stdout);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdout);
        }
        // Restore stdin
        if (saved_stdin != -1)
        {
            dup2(saved_stdin, STDIN_FILENO);
            close(saved_stdin);
        }
    }
}

/*
void menu_mode(void)
{
    int choice;

    do
    {
        printf("\n--- Menu Mode ---\n");
        printf("1. Change directory\n");
        printf("2. List files\n");
        printf("3. Show current directory\n");
        printf("0. Back to main menu\n");
        printf("Choose an option: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Please enter a number.\n");

            while (getchar() != '\n')
                ;

            choice = -1;
            continue;
        }

        switch (choice)
        {
            case 1:
                printf("Change directory selected.\n");
                break;

            case 2:
                printf("List files selected.\n");
                break;

            case 3:
                printf("Show current directory selected.\n");
                break;

            case 0:
                printf("Returning to main menu...\n");
                break;

            default:
                printf("Invalid option. Try again.\n");
        }

    } while (choice != 0);
}

 
int welcome_screen(void)
{
    int choice;
    do
    {
        clean_screen();

        print_separator_line();
        print_centered("Welcome to OCSH");
        print_separator_line();
        printf("\nThis is a simple shell program that allows you to execute commands and manage files.\n\n");

        printf("1. Manual mode\n");
        printf("2. Menu mode\n");
        printf("0. Exit\n");
        printf("Choose an option: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Please enter a number.\n");
            choice = -1;
            
        }

        int c;
        while ((c = getchar()) != '\n' && c != EOF)
                ;

        if (choice == -1)
            continue;

        switch (choice)
        {
            case 1:
                manual_mode();
                break;

            case 2:
                menu_mode();
                break;

            case 0:
                break;

            default:
                printf("Invalid option. Try again.\n");
        }

    } while (choice != 0);


    return 0;
}
*/
int main(void)
{
    manual_mode();
    return 0;
}
