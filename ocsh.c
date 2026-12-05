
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
#include <stddef.h>
#include <limits.h>
#define MAX_HISTORY 100
#define MAX_COMMAND_LENGTH 100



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
    EXPORT,
    INCREMENT,
    UNKNOWN
};
enum command parse_command(const char *input)
{
    size_t len = strlen(input);

    if (len > 2 && strcmp(input + len - 2, "++") == 0)
    {
        return INCREMENT;
    }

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
    else if (strcmp(input, "export") == 0)
    {
        return EXPORT;
    }
    else
    {
        return UNKNOWN;
    }
}

char history[MAX_HISTORY][MAX_COMMAND_LENGTH]; // Circular buffer for command history
int history_count = 0; // Number of commands stored in history
int last_exit_status = 0; // Last exit status of a command
pid_t last_background_pid = 0; // Last background process PID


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

    // Display available commands and their descriptions    
    void info(void)
    {
        printf("Available commands:\n");

        // Navigation
        printf("  go <path>          - Change the current directory to <path>\n");
        printf("  path               - Display the current working directory\n");

        // File and directory listing
        printf("  list               - List files in the current directory\n");
        printf("  list -l            - List files in long format\n");

        // File and directory operations
        printf("  show <file>        - Display the contents of a file\n");
        printf("  copy <src> <dest>  - Copy a file\n");
        printf("  copy -r <src> <dest> - Copy a directory recursively\n");
        printf("  move <src> <dest>  - Move or rename a file\n");
        printf("  move -r <src> <dest> - Move or rename a directory recursively\n");
        printf("  del <target>       - Delete a file or directory\n");
        printf("  newdir <name>      - Create a new directory\n");
        printf("  newfile <name>     - Create a new empty file\n");

        // Output and information
        printf("  say <message>      - Print a message to the console\n");
        printf("  info               - Display available commands\n");
        printf("  clean              - Clear the terminal screen\n");

        // History and configuration
        printf("  past               - Display command history\n");
        printf("  export NAME=VALUE  - Create or update an environment variable\n");

        // Script-related operations
        printf("  i++                - Increment a numeric environment variable\n");
        printf("  if <condition>     - Start a conditional block\n");
        printf("  else               - Execute the alternative conditional block\n");
        printf("  endif              - End a conditional block\n");
        printf("  for <var> in <values> - Start a for loop\n");
        printf("  endfor             - End a for loop\n");
        printf("  while <condition>  - Start a while loop\n");
        printf("  endwhile           - End a while loop\n");

        // Shell control
        printf("  quit               - Return from Manual Mode to the main menu\n");

        // Special operators
        printf("\nSpecial operators:\n");
        printf("  >                  - Redirect output (overwrite)\n");
        printf("  >>                 - Redirect output (append)\n");
        printf("  <                  - Redirect input\n");
        printf("  &                  - Execute a command in the background\n");
        printf("  ->                 - Connect commands using a pipe\n");
        printf("  $VAR / ${VAR}      - Expand environment variables\n");
        printf("  $?                 - Display the last exit status\n");
        printf("  $!                 - Display the last background process PID\n");
        printf("  $(command)         - Command substitution\n");
        printf("  `command`          - Command substitution using backticks\n");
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
            if(background){
                last_background_pid = pid;
            }
            if(!background){
                int status;

                while(waitpid(pid, &status, 0) == -1){
                    

                    if(errno == EINTR)
                        continue;
                    
                    perror("waitpid");
                    return;
                }
                
                if(WIFEXITED(status)){
                    last_exit_status = WEXITSTATUS(status);

                }else if(WIFSIGNALED(status)){
                        last_exit_status = 128 + WTERMSIG(status);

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
            //
        }
    }


    //export
    void export_variable(char *input)
    {
        char *equal = strchr(input, '=');

        if (equal == NULL)
        {
            printf("export: invalid syntax. Use NAME=VALUE\n");
            return;
        }

        *equal = '\0';

        char *name = input;
        char *value = equal + 1;

        if (name[0] == '\0')
        {
            printf("export: variable name cannot be empty\n");
            return;
        }

        if (setenv(name, value, 1) == -1)
        {
            perror("export");
        }
    }
    //$NAME
    char *expand_variable(char *input)
    {
        static char result[1024];
        char *src = input;
        char *dst = result;

        while(*src != '\0'){
            if(*src == '$'){

                src++;

                if (*src == '?')
                {
                    char status[20];

                    snprintf(status, sizeof(status), "%d", last_exit_status);

                    for (int j = 0; status[j] != '\0'; j++)
                    {
                        *dst++ = status[j];
                    }

                    src++;
                    continue;
                }

                if (*src == '!')
                {
                    char pid_str[20];

                    snprintf(pid_str, sizeof(pid_str), "%d", (int)last_background_pid);

                    for (int j = 0; pid_str[j] != '\0'; j++)
                    {
                        *dst++ = pid_str[j];
                    }

                    src++;
                    continue;
                }

                int braced = 0;
                
                if(*src == '{'){
                    braced = 1;
                    src++;
                }
                char name[256];
                int i = 0;

                while((*src >= 'A' && *src <= 'Z')||
                      (*src >= 'a' && *src <= 'z')||
                      (*src >= '0' && *src <= '9')||
                       *src == '_')
                    {
                        name[i++] = *src++;                        
                    }
                name[i] = '\0';
                
                if(braced && *src == '}')
                    src++;

                char *value = getenv(name);
                if(value != NULL){
                    while(*value != '\0' && (size_t)(dst - result) < sizeof(result) - 1)
                        *dst++ = *value++;
                }
            }
            else{
                *dst++ = *src++;
            }
        }

        *dst = '\0';
        return result;
    }

    char *extract_substitution(char *input)
    {
        static char sub_command[1024];

        char *start = strstr(input, "$(");

        if (start == NULL)
            return NULL;

        start += 2;

        char *end = strchr(start, ')');

        if (end == NULL)
            return NULL;

        size_t length = end - start;

        if (length >= sizeof(sub_command))
            return NULL;

        strncpy(sub_command, start, length);
        sub_command[length] = '\0';

        return sub_command;
    }
    
    char *extract_backticks(char *input)
    {
        static char sub_command[1024];

        char *start = strchr(input, '`');

        if (start == NULL)
            return NULL;

        start++;

        char *end = strchr(start, '`');

        if (end == NULL)
            return NULL;

        size_t length = end - start;

        if (length >= sizeof(sub_command))
            return NULL;

        strncpy(sub_command, start, length);
        sub_command[length] = '\0';

        return sub_command;
    }
    char *command_substitution(char *command)
    {
        int pipe_fd[2];

        if (pipe(pipe_fd) == -1)
        {
            perror("pipe");
            return NULL;
        }

        pid_t pid = fork();

        if (pid == -1)
        {
            perror("fork");
            close(pipe_fd[0]);
            close(pipe_fd[1]);
            return NULL;
        }

        if (pid == 0)
        {
            close(pipe_fd[0]);

            dup2(pipe_fd[1], STDOUT_FILENO);
            close(pipe_fd[1]);

            // Check if the command contains a pipeline
            if (strstr(command, "->") != NULL)
            {
                execute_pipe(command);
                _exit(EXIT_SUCCESS);
            }

            char *args[MAX_COMMAND_LENGTH / 2 + 2];
            size_t i = 0;

            char *token = strtok(command, " \t\n");

            while (token != NULL && i < MAX_COMMAND_LENGTH / 2)
            {
                args[i++] = token;
                token = strtok(NULL, " \t\n");
            }

            args[i] = NULL;

            if (args[0] != NULL)
                execvp(translate_pipe_command(args[0]), args);

            _exit(EXIT_FAILURE);
        }

        close(pipe_fd[1]);

        static char output[4096];
        size_t total = 0;
        ssize_t bytes;

        while (total < sizeof(output) - 1 &&
            (bytes = read(pipe_fd[0], output + total,
                            sizeof(output) - 1 - total)) > 0)
        {
            total += bytes;
        }

        output[total] = '\0';
        close(pipe_fd[0]);

        waitpid(pid, NULL, 0);

        while (total > 0 &&
            (output[total - 1] == '\n' || output[total - 1] == '\r'))
        {
            output[--total] = '\0';
        }

        return output;
    }

    char *command_generator(const char *text, int state)
    {
        static int index;
        static const char *commands[] = {
            "go", "path", "list", "say", "info",
            "past", "show", "copy", "move", "del",
            "newdir", "newfile", "quit", "export",
            "osinfo", NULL
        };

        if (state == 0)
            index = 0;

        while (commands[index] != NULL)
        {
            const char *name = commands[index++];

            if (strncmp(name, text, strlen(text)) == 0)
                return strdup(name);
        }

        return NULL;
    }

    char **command_completion(const char *text, int start, int end)
    {
        (void)end;

        if (start == 0)
            return rl_completion_matches(text, command_generator);

        return NULL;
    }


    int execute_command(char *cmd, char *option, char *argument,
                    char *destination, char *redir_type, int background)
    {
        switch (parse_command(cmd))
        {
            case QUIT:
                return 1;

            case GO:
                if (argument != NULL)
                    go(argument);
                else
                    say("Please provide a path.");
                break;

            case PATH:
                path();
                break;

            case LIST:
                if (option != NULL && strcmp(option, "-l") == 0)
                    list_long();
                else if (option != NULL)
                    printf("Invalid option for list command. Use '-l' for long format.\n");
                else
                    list();
                break;

            case SAY:
                if (argument != NULL)
                {
                    argument = expand_variable(argument);
                    say(argument);
                }
                else
                    say("Please provide a message to say.");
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
                    argument = expand_variable(argument);
                    show(argument);
                }
                else if (redir_type != NULL && strcmp(redir_type, "<") == 0)
                {
                    char buffer[1024];
                    ssize_t bytes;

                    while ((bytes = read(STDIN_FILENO, buffer, sizeof(buffer))) > 0)
                        write(STDOUT_FILENO, buffer, bytes);
                }
                else
                    say("Please provide a file to show.");
                break;

            case COPY:
                if (argument != NULL && destination != NULL)
                    copy(argument, destination, option);
                else if (argument == NULL)
                    say("Please provide a source file for the copy command.");
                else
                    say("Please provide a destination for the copy command.");
                break;

            case MOVE:
                if (argument != NULL && destination != NULL)
                    move(argument, destination, option);
                else if (argument == NULL)
                    say("Please provide a source file for the move command.");
                else
                    say("Please provide a destination for the move command.");
                break;

            case DEL:
                if (argument != NULL)
                    del(argument, option);
                else
                    say("Please provide a target file or directory for the del command.");
                break;

            case NEWDIR:
                if (argument != NULL)
                    newdir(argument);
                else
                    say("Please provide a name for the new directory.");
                break;

            case NEWFILE:
                if (argument != NULL)
                    newfile(argument);
                else
                    say("Please provide a name for the new file.");
                break;

            case CLEAN:
                clean_screen();
                break;

            case EXPORT:
                if (argument != NULL)
                    export_variable(argument);
                else
                    printf("Usage: export NAME=VALUE\n");
                break;

            case INCREMENT:
            {
                char variable[256];
                size_t len = strlen(cmd);

                if (len <= 2 || len - 2 >= sizeof(variable))
                {
                    printf("ocsh: invalid increment\n");
                    break;
                }

                strncpy(variable, cmd, len - 2);
                variable[len - 2] = '\0';

                char *value = getenv(variable);

                if (value == NULL)
                {
                    printf("ocsh: variable '%s' not found\n", variable);
                    break;
                }

                char *endptr;
                errno = 0;
                long number = strtol(value, &endptr, 10);

                if (errno != 0 || *endptr != '\0' || number == LONG_MAX)
                {
                    printf("ocsh: variable '%s' is not a valid integer\n", variable);
                    break;
                }

                char new_value[256];
                snprintf(new_value, sizeof(new_value), "%ld", number + 1);
                if (setenv(variable, new_value, 1) == -1)
                {
                    perror("setenv");
                }
                break;

            }
                
            default:
                execute_external_command(cmd, option, argument, NULL, NULL, background);
                break;
        }

        return 0;
    }

    void load_ocshrc();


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
    sa_chld.sa_flags = 0;
    sigaction(SIGCHLD, &sa_chld, NULL);


    clean_screen();

    print_separator_line();
    print_centered("Manual Mode");
    print_separator_line();

    load_ocshrc();

    rl_attempted_completion_function = command_completion;

    while (1)
    {d
        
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

        char *sub_command = extract_substitution(command);
        char *backtick_command = extract_backticks(command);

        if (backtick_command != NULL)
        {
            char *result = command_substitution(backtick_command);

            if (result != NULL)
            {
                char new_command[100];

                char *start = strchr(command, '`');
                char *end = strchr(start + 1, '`');

                if (start != NULL && end != NULL)
                {
                    *start = '\0';

                    snprintf(new_command, sizeof(new_command),
                            "%s%s%s", command, result, end + 1);

                    strcpy(command, new_command);
                }
            }
        }

        if (sub_command != NULL)
        {
            char *result = command_substitution(sub_command);

            if (result != NULL)
            {
                char new_command[100];

                char *start = strstr(command, "$(");
                char *end = strchr(start, ')');

                if (start != NULL && end != NULL)
                {
                    *start = '\0';

                    snprintf(new_command, sizeof(new_command),
                            "%s%s%s", command, result, end + 1);

                    strcpy(command, new_command);
                }
            }
        }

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
        if (execute_command(cmd, option, argument,
                    destination, redir_type, background))
        {
            return;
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


void load_ocshrc(void)
{
    FILE *file = fopen(".ocshrc", "r");

    if (file == NULL)
        return;

    char line[1024];

    while (fgets(line, sizeof(line), file) != NULL)
    {
        line[strcspn(line, "\n")] = '\0';

        if (line[0] == '\0' || line[0] == '#')
            continue;

        char *cmd = strtok(line, " \t");

        if (cmd == NULL)
            continue;

        char *argument = strtok(NULL, "\n");
        char *option = NULL;

        if (argument != NULL)
        {
            while (*argument == ' ' || *argument == '\t')
                argument++;

            if (*argument == '-')
            {
                option = strtok(argument, " \t");
                argument = strtok(NULL, "\n");
            }
        }

        execute_command(cmd, option, argument, NULL, NULL, 0);
    }

    fclose(file);
}

int evaluate_condition(char *condition)
{

    condition = expand_variable(condition);

    int a, b;
    char operator[10];

    if (sscanf(condition, "%d %9s %d", &a, operator, &b) != 3)
    {
        printf("ocsh: invalid condition\n");
        return 0;
    }

    if (strcmp(operator, "-eq") == 0)
        return a == b;

    if (strcmp(operator, "-ne") == 0)
        return a != b;

    if (strcmp(operator, "-gt") == 0)
        return a > b;

    if (strcmp(operator, "-lt") == 0)
        return a < b;

    if (strcmp(operator, "-ge") == 0)
        return a >= b;

    if (strcmp(operator, "-le") == 0)
        return a <= b;

    printf("ocsh: unknown operator '%s'\n", operator);
    return 0;
}



void execute_for_loop(char *variable, char *values, char *commands)
{
    char *value = strtok(values, " \t");

    while (value != NULL)
    {
        setenv(variable, value, 1);

        char *command = strtok(commands, "\n");

        while (command != NULL)
        {
            char line[1024];

            strcpy(line, command);

            // Expand variables before execution
            char *expanded = expand_variable(line);

            char *cmd = strtok(expanded, " \t");
            char *argument = strtok(NULL, "");

            if (cmd != NULL)
            {
                if (parse_command(cmd) == SAY && argument != NULL)
                    execute_command(cmd, NULL, argument, NULL, NULL, 0);
                else
                    execute_command(cmd, NULL, argument, NULL, NULL, 0);
            }

            command = strtok(NULL, "\n");
        }

        value = strtok(NULL, " \t");
    }
}


void run_script(const char *filename)
{
    FILE *file = fopen(filename, "r");

    if (file == NULL)
    {
        perror("ocsh");
        return;
    }

    char line[1024];

    int execute_block = 1;
    char loop_variable[100];
    char loop_values[1024];
    char loop_commands[10000] = "";
    int inside_for = 0;
    int inside_while = 0;
    char while_condition[256];
    char while_commands[10000] = "";

    while (fgets(line, sizeof(line), file) != NULL)
    {
        line[strcspn(line, "\n")] = '\0';

       
        // Ignore empty lines and comments
        if (line[0] == '\0' || line[0] == '#')
            continue;

        // Display the command being executed
        //printf("ocsh> %s\n", line);


        char *script_line = line;

        while (*script_line == ' ' || *script_line == '\t')
            script_line++;

        if (strncmp(script_line, "if ", 3) == 0)
        {
            execute_block = evaluate_condition(script_line + 3);
            printf("ocsh> %s\n", script_line);
            continue;
        }

        if (strcmp(script_line, "else") == 0)
        {
            execute_block = !execute_block;
            printf("ocsh> else\n");
            continue;
        }

        if (strcmp(script_line, "endif") == 0)
        {
            execute_block = 1;
            printf("ocsh> endif\n");
            continue;
        }

        if (!execute_block)
            continue;

        memmove(line, script_line, strlen(script_line) + 1);

        //while loop handling
        if (strncmp(line, "while ", 6) == 0)
        {
            snprintf(while_condition, sizeof(while_condition), "%s", line + 6);
            while_commands[0] = '\0';
            inside_while = 1;
            continue;
        }

        if (strcmp(line, "endwhile") == 0)
        {
            inside_while = 0;

            char temp_filename[] = "/tmp/ocsh_while_XXXXXX";
            int fd = mkstemp(temp_filename);

            if (fd == -1)
            {
                perror("mkstemp");
                continue;
            }

            FILE *temp_file = fdopen(fd, "w");
            
            if (temp_file == NULL)
            {
                perror("fdopen");
                close(fd);
                unlink(temp_filename);
                continue;
            }

            fputs(while_commands, temp_file);
            fclose(temp_file);

            while (evaluate_condition(while_condition))
            {
                run_script(temp_filename);
            }

            unlink(temp_filename);
            continue;
        }

        if (inside_while)
        {
            strcat(while_commands, line);
            strcat(while_commands, "\n");
            continue;
        }



        //for loop handling

        if (strncmp(line, "for ", 4) == 0)
        {
            char *saveptr;
            char *token = strtok_r(line + 4, " \t", &saveptr);

            if (token == NULL)
            {
                printf("ocsh: invalid for syntax\n");
                continue;
            }

            strcpy(loop_variable, token);

            token = strtok_r(NULL, " \t", &saveptr);

            if (token == NULL || strcmp(token, "in") != 0)
            {
                printf("ocsh: expected 'in' after variable\n");
                continue;
            }

            loop_values[0] = '\0';

            char *values_start = saveptr;

            if (values_start != NULL)
            {
                while (*values_start == ' ' || *values_start == '\t')
                    values_start++;

                snprintf(loop_values, sizeof(loop_values), "%s", values_start);
            }

            loop_commands[0] = '\0';
            inside_for = 1;

            continue;
        }

        if (strcmp(line, "endfor") == 0)
        {
            inside_for = 0;

            char temp_filename[] = "/tmp/ocsh_loop_XXXXXX";
            int fd = mkstemp(temp_filename);

            if (fd == -1)
            {
                perror("mkstemp");
                continue;
            }

            FILE *temp_file = fdopen(fd, "w");

            if (temp_file == NULL)
            {
                perror("fdopen");
                close(fd);
                unlink(temp_filename);
                continue;
            }

            fputs(loop_commands, temp_file);
            fclose(temp_file);

            char values_copy[1024];
            snprintf(values_copy, sizeof(values_copy), "%s", loop_values);

            char *saveptr;
            char *value = strtok_r(values_copy, " \t", &saveptr);

            while (value != NULL)
            {
                setenv(loop_variable, value, 1);
                run_script(temp_filename);

                value = strtok_r(NULL, " \t", &saveptr);
            }

            unlink(temp_filename);
            continue;
        }

        if (inside_for)
        {
            strcat(loop_commands, line);
            strcat(loop_commands, "\n");
            continue;
        }

        // Handle command substitution: $(...)
        char *sub_command = extract_substitution(line);

        if (sub_command != NULL)
        {
            char *result = command_substitution(sub_command);

            if (result != NULL)
            {
                char new_command[1024];
                char *start = strstr(line, "$(");
                char *end = strchr(start, ')');

                if (start != NULL && end != NULL)
                {
                    *start = '\0';

                    snprintf(new_command, sizeof(new_command),
                             "%s%s%s", line, result, end + 1);

                    strcpy(line, new_command);
                }
            }
        }

        // Handle backticks
        char *backtick_command = extract_backticks(line);

        if (backtick_command != NULL)
        {
            char *result = command_substitution(backtick_command);

            if (result != NULL)
            {
                char new_command[1024];
                char *start = strchr(line, '`');
                char *end = strchr(start + 1, '`');

                if (start != NULL && end != NULL)
                {
                    *start = '\0';

                    snprintf(new_command, sizeof(new_command),
                             "%s%s%s", line, result, end + 1);

                    strcpy(line, new_command);
                }
            }
        }

        // Handle pipelines
        if (strstr(line, "->") != NULL)
        {
            execute_pipe(line);
            continue;
        }

        // Parse command and arguments
        char *cmd = strtok(line, " \t");
        char *option = NULL;
        char *argument = NULL;
        char *destination = NULL;

        char argument_buffer[1024] = "";
        char *token = strtok(NULL, " \t");

        while (token != NULL)
        {
            if (token[0] == '-')
            {
                option = token;
            }
            else if (parse_command(cmd) == SAY)
            {
                if (argument_buffer[0] != '\0')
                    strcat(argument_buffer, " ");

                strcat(argument_buffer, token);
            }
            else if (argument == NULL)
            {
                argument = token;
            }
            else
            {
                destination = token;
            }

            token = strtok(NULL, " \t");
        }

        if (cmd == NULL)
            continue;

        if (parse_command(cmd) == SAY && argument_buffer[0] != '\0')
            argument = argument_buffer;

        if (argument != NULL)
            argument = expand_variable(argument);

        if (execute_command(cmd, option, argument,
                            destination, NULL, 0))
        {
            break;
        }
    }

    fclose(file);
}


int main(int argc, char *argv[])
{
    

    if (argc > 1)
    {
        run_script(argv[1]);
    }
    else
    {
        manual_mode();
    }

    return 0;
}
