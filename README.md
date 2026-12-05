# OCSH (Our Custom Shell)

OCSH is a custom mini-shell written in C as an Operating Systems project. It combines a small set of built-in commands and aliases with standard Linux process execution, GNU Readline input, pipelines, redirection, environment variables, command substitution, and a simple script interpreter.

OCSH has its own deliberately limited command language. It is not a Bash-compatible shell; unsupported Bash features are not implied by the syntax documented here.

## Table of Contents

- [Features](#features)
- [Supported Commands](#supported-commands)
- [Supported Syntax](#supported-syntax)
- [Requirements and Dependencies](#requirements-and-dependencies)
- [Installation](#installation)
- [Compilation](#compilation)
- [Running OCSH](#running-ocsh)
- [Usage Examples](#usage-examples)
- [Project Structure](#project-structure)
- [Technical Implementation](#technical-implementation)
- [Implementation Limitations](#implementation-limitations)

## Features

### Interactive Shell and Execution Modes

- Interactive prompt with GNU Readline.
- Script mode for executing a file passed as the first command-line argument.
- Startup banner and terminal-width separator display in interactive mode.
- Commands are parsed by whitespace and executed in the same shell process or by a child process.

### Built-in Commands and Aliases

- Navigation and working-directory commands.
- File and directory operations implemented through common Linux utilities.
- Command history, environment export, screen clearing, and status information.
- Integer environment-variable incrementing with `i++`-style syntax.

### External Command Execution

- External executables are resolved and launched with `execvp`.
- Foreground commands wait for their child process.
- Exit status and the last background process PID are retained for expansion.

### Pipes and I/O Redirection

- Pipelines use `->` as the separator.
- Multiple pipeline stages are forked concurrently and connected with `pipe`.
- Output redirection supports overwrite (`>`) and append (`>>`).
- Input redirection supports `<` for standalone commands.
- Pipeline output redirection is limited to the last pipeline stage.

### Process Management

- `fork` creates child processes.
- `waitpid` reaps foreground children and pipeline stages.
- `execvp` replaces child processes with external programs.
- A trailing `&` starts an external command in the background.
- `SIGCHLD` and a non-blocking reap loop handle completed background children.

### Signal Handling

- `SIGINT` clears the current Readline input and prints a new line.
- Child processes restore `SIGINT` to its default behavior.
- `SIGCHLD` sets a flag that triggers `waitpid(..., WNOHANG)` reaping.

### Environment Variables and Expansion

- `export NAME=VALUE` creates or updates a process environment variable.
- `$NAME` and `${NAME}` expand environment variables.
- `$?` expands to the last foreground command exit status.
- `$!` expands to the last background process PID.
- `i++` increments an integer environment variable named `i`.

### Command Substitution

- `$(command)` captures command output and replaces the expression in the input.
- Backtick syntax `` `command` `` provides the same substitution behavior.
- Substitutions can execute ordinary commands or a pipeline containing `->`.

### Configuration

- Interactive startup automatically loads `.ocshrc` from the current directory.
- `.ocshrc` accepts blank lines, comments beginning with `#`, and commands.
- Script control structures and ordinary commands are not reloaded as script files.

### History and Completion

- Readline stores interactive input in memory and supports normal line-editing/history navigation.
- `past` prints the shell's command-history list.
- Tab completion offers OCSH command names at the start of a line.

### Scripts and Control Structures

- Running `./ocsh script.ocsh` reads and executes lines from the file.
- Scripts support `if`, `else`, `endif`, `for`, `endfor`, `while`, and `endwhile`.
- Conditions compare integer values using OCSH's supported comparison operators.
- Script loops execute temporary script files and expand variables before commands.

## Supported Commands

| OCSH command | Equivalent Linux command | Description |
|---|---|---|
| `quit` | Shell `exit` | Exit OCSH. |
| `go <path>` | `cd <path>` | Change the current working directory. |
| `path` | `pwd` | Print the current working directory. |
| `list` | `ls --color=auto` | List entries in the current directory. |
| `list -l` | `ls -l --color=auto` | List entries in long format. |
| `say <message>` | `echo <message>` | Print a message, including variable expansion where supported. |
| `info` | - | Print an available-command summary. |
| `past` | `history` | Print saved interactive commands with numbers. |
| `show <file>` | `cat <file>` | Print a file. With `<`, it can copy redirected standard input to output. |
| `copy <source> <destination>` | `cp <source> <destination>` | Copy a file. |
| `copy -r <source> <destination>` | `cp -r <source> <destination>` | Recursively copy a directory. |
| `move <source> <destination>` | `mv <source> <destination>` | Move or rename a file or directory. |
| `move -f <source> <destination>` | `mv -f <source> <destination>` | Force a move using the `-f` option. |
| `del <target>` | `rm <target>` | Delete a file or directory entry accepted by `rm`. |
| `del -r <target>` | `rm -r <target>` | Recursively delete a directory. |
| `newdir <name>` | `mkdir <name>` | Create a directory. |
| `newfile <name>` | `touch <name>` | Create an empty file or update a file timestamp. |
| `clean` | `clear` | Clear the terminal and move the cursor to the top-left. |
| `export NAME=VALUE` | Environment assignment | Set or update an environment variable with `setenv`. |
| `NAME++` | - | Increment an integer environment variable named `NAME`. |

Any command not recognized by the built-in parser is passed to `execvp`, so a normal Linux executable or utility can be invoked directly.

## Supported Syntax

| Syntax | Meaning |
|---|---|
| `>` | Redirect command output to a file, truncating existing content. |
| `>>` | Redirect command output to a file, appending to existing content. |
| `<` | Redirect standard input from a file for a standalone command. |
| `&` | Run a standalone external command in the background when placed at the end of the line. |
| `->` | Separate pipeline stages. |
| `$VAR` | Expand environment variable `VAR`. |
| `${VAR}` | Expand environment variable `VAR` with explicit braces. |
| `$?` | Expand to the last foreground command's exit status. |
| `$!` | Expand to the most recently recorded background process PID. |
| `$(command)` | Substitute the captured output of `command`. |
| `` `command` `` | Substitute the captured output of `command` using backticks. |
| `i++` | Increment the integer environment variable `i` by one. The parser also accepts the equivalent for another variable name, such as `count++`. |

The redirection parser uses `>` and `>>` for stdout and `<` for stdin. Output redirection in a pipeline is only accepted on the final stage.

## Requirements and Dependencies

### Required

- A Linux environment, including Ubuntu or Ubuntu through WSL.
- GCC for compiling `ocsh.c`.
- GNU Make for the provided `Makefile`.
- GNU Readline development files and headers.
- Git to clone the repository.

### Optional

- Standard Linux utilities used by built-in aliases and external commands, such as `ls`, `cat`, `cp`, `mv`, `rm`, `mkdir`, `touch`, and `pwd`.

Install the Ubuntu/WSL packages with:

```bash
sudo apt update
sudo apt install build-essential gcc make git libreadline-dev
```

## Installation

```bash
git clone https://github.com/raxorchadi/ocsh.git
cd ocsh
```

## Compilation

Compile the shell with the Makefile:

```bash
make
```

This builds `ocsh` from `ocsh.c` with `gcc -Wall -Wextra -g -lreadline`.

Remove the compiled executable with:

```bash
make clean
```

After cleaning, run `make` again to rebuild the shell.

## Running OCSH

### Interactive Mode

```bash
./ocsh
```

OCSH clears the screen, prints its separator/header, loads `.ocshrc` from the current directory if present, and displays:

```text
ocsh>
```

Enter built-in commands, external Linux commands, pipelines, redirections, or background commands at the prompt.

### Script Mode

```bash
./ocsh script.ocsh
```

In script mode, OCSH opens the specified file and reads it line by line. Scripts do not display the interactive prompt header.

## Usage Examples

### 1. Basic Built-in Commands

```text
ocsh> say Hello from OCSH
ocsh> path
ocsh> info
ocsh> past
ocsh> quit
```

### 2. File and Directory Operations

```text
ocsh> go /tmp
ocsh> path
ocsh> newdir demo
ocsh> newfile demo/example.txt
ocsh> copy demo/example.txt demo/copied.txt
ocsh> copy -r demo demo-copy
ocsh> show demo/copied.txt
ocsh> move demo/copied.txt demo/moved.txt
ocsh> del demo/moved.txt
ocsh> del -r demo-copy
ocsh> list
ocsh> list -l
```

### 3. Pipes

Use `->` rather than the Bash `|` character:

```text
ocsh> list -> show
ocsh> list -> grep .c
ocsh> list -> grep test -> wc -l
```

OCSH translates some pipeline aliases, for example `list` to `ls`, `show` to `cat`, and `say` to `echo`.

### 4. Input and Output Redirection

```text
ocsh> list > files.txt
ocsh> list >> files.txt
ocsh> show < files.txt
```

The final stage of a pipeline can redirect output:

```text
ocsh> list -> grep .c > c-files.txt
ocsh> list -> grep .c >> c-files.txt
```

### 5. Background Processes

Place `&` at the end of a standalone external command:

```text
ocsh> sleep 5 &
ocsh> echo $!
```

The shell records the child PID for `$!`. The `&` implementation is for standalone external commands, not pipeline stages.

### 6. Environment Variables

```text
ocsh> export USER=CHADI
ocsh> export PROJECT=OCSH
ocsh> say Hello $USER
ocsh> say Project $PROJECT
ocsh> say Project ${PROJECT}
```

Use `NAME++` to increment an integer environment variable:

```text
ocsh> export i=1
ocsh> i++
ocsh> say $i
```

### 7. Exit Status and Background PID

```text
ocsh> ls
ocsh> say $?
ocsh> missing-command
ocsh> say $?
ocsh> sleep 3 &
ocsh> say $!
```

`$?` is updated by foreground external-command execution. If a built-in or fork failure does not execute `execute_external_command`, it retains the previous status.

### 8. Command Substitution

```text
ocsh> say $(path)
ocsh> say `path`
ocsh> say $(list)
ocsh> echo $(list -> grep .c)
```

Command substitution output is stripped of trailing newline and carriage-return characters before insertion into the input line.

### 9. Configuration with `.ocshrc`

Create a `.ocshrc` in the directory from which OCSH is started:

```bash
# Startup configuration
export USER=CHADI
export PROJECT=OCSH
export i=1

say Welcome to $PROJECT
path
```

Start OCSH from that directory:

```bash
./ocsh
```

Lines beginning with `#` are ignored. Blank lines are ignored. `.ocshrc` is loaded only for interactive startup.

### 10. History and Tab Completion

Press Tab to complete a built-in command name at the beginning of a line:

```text
ocsh> li<Tab>
```

Use the Readline arrow keys to navigate history, or run:

```text
ocsh> past
```

### 11. Conditional Statements

Script syntax uses integer conditions and `-eq`, `-ne`, `-gt`, `-lt`, `-ge`, or `-le`:

```bash
export score=10

if $score -ge 10
    say score is high
else
    say score is low
endif

if 3 -eq 4
    say this is false
endif
```

Conditions are expanded with `$VAR` before parsing.

### 12. For Loops

```bash
for name in Alice Bob Charlie
    say Hello $name
endfor
```

The loop variable is exported as an environment variable for each value. A loop can contain ordinary script commands.

### 13. While Loops and Increment Operations

```bash
export i=1

while $i -le 3
    say Hello $i
    i++
endwhile

say Script continues
```

The condition is evaluated again after each execution of the loop body. `i++` increments the variable for the next iteration.

## Project Structure

```text
.
|-- Makefile
|-- README.md
|-- .ocshrc
|-- ocsh.c
|-- ocsh
|-- test.ocsh
`-- test.txt
```

- `ocsh.c` contains the shell implementation.
- `Makefile` builds the executable and provides `make clean`.
- `.ocshrc` is an example interactive startup configuration.
- `test.ocsh` is an example script containing environment, `while`, and `say` commands.
- `test.txt` is a small example text file.
- `ocsh` is the compiled executable currently present in the repository.

## Technical Implementation

### Parsing and Execution

- `parse_command` identifies built-in command names and `NAME++` increments.
- `manual_mode` reads interactive input with `readline`.
- `execute_command` dispatches built-ins and external commands.
- `run_script` reads script files and implements control structures.
- Scripts and interactive input use separate parsers, so they do not support identical argument handling.

### Processes

- `fork` creates child processes.
- `execvp` resolves external executables and replaces a child process image.
- `waitpid` waits for foreground and pipeline children.
- `WEXITSTATUS` and `WTERMSIG` derive external foreground exit status.
- `WNOHANG` allows `SIGCHLD` processing to reap completed background children without blocking.

### Pipes and Redirection

- `execute_pipe` splits a pipeline on `->`, creates all required pipes, forks every stage, and performs `dup2` connections.
- `handle_rediriction` opens files and duplicates file descriptors onto stdin or stdout.
- Standalone redirection saves and restores the shell's descriptor copies around command execution.

### Variables and Substitution

- `export_variable` updates process environment variables with `setenv`.
- `expand_variable` expands `$VAR`, `${VAR}`, `$?`, and `$!`.
- `command_substitution` runs a command or pipeline into a pipe and captures its stdout.
- `extract_substitution` and `extract_backticks` locate the two supported substitution forms.

### Signals and Input

- `sigint_handler` redraws the Readline prompt and clears the current input.
- `sigchld_handler` records child completion for later reaping.
- `rl_attempted_completion_function` and `rl_completion_matches` provide command-name completion.

### Scripts

- `evaluate_condition` parses integer comparisons.
- `execute_for_loop` is an additional loop helper.
- `run_script` implements `if` blocks, `else`, `for`/`endfor`, and `while`/`endwhile`.
- Loop bodies are written to temporary files under `/tmp` and executed through `run_script`.

### Libraries

- Standard C library for memory, string, file, and integer operations.
- POSIX process APIs: `fork`, `execvp`, `waitpid`, `pipe`, `dup2`, `open`, `close`, and `getcwd`.
- GNU Readline and Readline history for interactive editing and recall.
- POSIX signal and environment APIs: `sigaction`, `setenv`, and `getenv`.

## Implementation Limitations

- OCSH is a mini-shell, not a Bash-compatible shell.
- The pipeline separator is `->`; standard Bash `|` is not parsed as a pipeline operator.
- Input redirection inside pipelines is not supported.
- Output redirection inside pipelines is accepted only on the final stage.
- Background execution is implemented for standalone external commands; it is not a pipeline background operator.
- A pipeline stage that uses `cd` through the `go` alias cannot change the parent shell's working directory because it executes in a child process.
- Script redirection and trailing `&` background syntax are not implemented by `run_script`.
- `if`/`else` state is global within a script and nested control structures are not reliably supported.
- A script loop body is implemented through temporary files under `/tmp`.
- Interactive command storage is limited to 100 entries, and each interactive command buffer is limited to 100 characters.
- Environment variable and command-substitution buffers have fixed sizes.
- Tab completion provides command names at the start of a line; it does not provide file or directory completion.
