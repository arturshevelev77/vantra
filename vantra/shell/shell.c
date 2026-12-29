/*
 * Vantra minimal shell.
 *
 * Built-in commands: cd, ls, cat, pwd, help, exit.
 * Any other command is started from PATH via posix_spawnp().
 *
 * Usage:
 *   vantra-shell              interactive mode (or reads stdin)
 *   vantra-shell -c "command"
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

#define MAX_ARGS 128
#define COPY_BUFFER_SIZE 8192
#define DEFAULT_HOME "/boot/home"

static int last_status = 0;

static void
print_error(const char *command, const char *argument)
{
	if (argument != NULL) {
		fprintf(stderr, "vantra-shell: %s: %s: %s\n", command, argument,
			strerror(errno));
	} else {
		fprintf(stderr, "vantra-shell: %s: %s\n", command,
			strerror(errno));
	}
}

/*
 * Splits the line into arguments in place. Supports single quotes, double
 * quotes and backslash escaping; does not expand variables or globs.
 * Returns the argument count, or -1 on a syntax error.
 */
static int
tokenize(char *line, char *argv[], int maxArgs)
{
	int argc = 0;
	char *p = line;

	while (*p != '\0') {
		while (isspace((unsigned char)*p))
			p++;
		if (*p == '\0')
			break;

		if (argc >= maxArgs - 1) {
			fprintf(stderr, "vantra-shell: слишком много аргументов\n");
			return -1;
		}

		char *out = p;
		argv[argc++] = out;
		char quote = '\0';

		while (*p != '\0') {
			char c = *p;

			if (quote != '\0') {
				if (c == quote) {
					quote = '\0';
					p++;
					continue;
				}
				if (quote == '"' && c == '\\' && p[1] != '\0') {
					p++;
					c = *p;
				}
				*out++ = c;
				p++;
				continue;
			}

			if (c == '"' || c == '\'') {
				quote = c;
				p++;
				continue;
			}
			if (c == '\\' && p[1] != '\0') {
				p++;
				*out++ = *p++;
				continue;
			}
			if (isspace((unsigned char)c))
				break;

			*out++ = c;
			p++;
		}

		if (quote != '\0') {
			fprintf(stderr, "vantra-shell: незакрытая кавычка\n");
			return -1;
		}

		char next = *p;
		*out = '\0';
		if (next != '\0')
			p++;
	}

	argv[argc] = NULL;
	return argc;
}

static int
command_cd(int argc, char *argv[])
{
	if (argc > 2) {
		fprintf(stderr, "использование: cd [каталог]\n");
		return 2;
	}

	const char *target;
	if (argc == 2) {
		target = argv[1];
	} else {
		target = getenv("HOME");
		if (target == NULL || *target == '\0')
			target = DEFAULT_HOME;
	}

	if (chdir(target) != 0) {
		print_error("cd", target);
		return 1;
	}

	char cwd[PATH_MAX];
	if (getcwd(cwd, sizeof(cwd)) != NULL)
		setenv("PWD", cwd, 1);

	return 0;
}

static int
command_pwd(int argc, char *argv[])
{
	(void)argv;
	if (argc > 1) {
		fprintf(stderr, "использование: pwd\n");
		return 2;
	}

	char cwd[PATH_MAX];
	if (getcwd(cwd, sizeof(cwd)) == NULL) {
		print_error("pwd", NULL);
		return 1;
	}

	printf("%s\n", cwd);
	return 0;
}

struct entry {
	char *name;
	int isDirectory;
};

static int
compare_entries(const void *a, const void *b)
{
	const struct entry *left = a;
	const struct entry *right = b;
	return strcmp(left->name, right->name);
}

static void
free_entries(struct entry *entries, size_t count)
{
	for (size_t i = 0; i < count; i++)
		free(entries[i].name);
	free(entries);
}

static int
join_path(const char *directory, const char *name, char **result)
{
	size_t directoryLength = strlen(directory);
	size_t nameLength = strlen(name);
	int needSlash = directoryLength > 0
		&& directory[directoryLength - 1] != '/';

	char *path = malloc(directoryLength + needSlash + nameLength + 1);
	if (path == NULL)
		return -1;

	memcpy(path, directory, directoryLength);
	char *p = path + directoryLength;
	if (needSlash)
		*p++ = '/';
	memcpy(p, name, nameLength);
	p[nameLength] = '\0';

	*result = path;
	return 0;
}

static int
list_directory(const char *path, int printHeader)
{
	struct stat info;
	if (stat(path, &info) != 0) {
		print_error("ls", path);
		return 1;
	}

	if (!S_ISDIR(info.st_mode)) {
		printf("%s\n", path);
		return 0;
	}

	DIR *directory = opendir(path);
	if (directory == NULL) {
		print_error("ls", path);
		return 1;
	}

	struct entry *entries = NULL;
	size_t count = 0;
	size_t capacity = 0;
	int status = 0;

	for (;;) {
		errno = 0;
		struct dirent *item = readdir(directory);
		if (item == NULL) {
			if (errno != 0) {
				print_error("ls", path);
				status = 1;
			}
			break;
		}

		if (strcmp(item->d_name, ".") == 0
			|| strcmp(item->d_name, "..") == 0) {
			continue;
		}

		if (count == capacity) {
			size_t newCapacity = capacity == 0 ? 32 : capacity * 2;
			struct entry *grown = realloc(entries,
				newCapacity * sizeof(struct entry));
			if (grown == NULL) {
				fprintf(stderr, "vantra-shell: ls: недостаточно памяти\n");
				status = 1;
				break;
			}
			entries = grown;
			capacity = newCapacity;
		}

		char *name = strdup(item->d_name);
		if (name == NULL) {
			fprintf(stderr, "vantra-shell: ls: недостаточно памяти\n");
			status = 1;
			break;
		}

		char *fullPath = NULL;
		int isDirectory = 0;
		if (join_path(path, name, &fullPath) == 0) {
			struct stat entryInfo;
			if (stat(fullPath, &entryInfo) == 0)
				isDirectory = S_ISDIR(entryInfo.st_mode) ? 1 : 0;
			free(fullPath);
		}

		entries[count].name = name;
		entries[count].isDirectory = isDirectory;
		count++;
	}

	closedir(directory);

	if (count > 1)
		qsort(entries, count, sizeof(struct entry), compare_entries);

	if (printHeader)
		printf("%s:\n", path);

	for (size_t i = 0; i < count; i++) {
		printf("%s%s\n", entries[i].name,
			entries[i].isDirectory ? "/" : "");
	}

	free_entries(entries, count);
	return status;
}

static int
command_ls(int argc, char *argv[])
{
	if (argc == 1)
		return list_directory(".", 0);

	int status = 0;
	int printHeader = argc > 2;
	for (int i = 1; i < argc; i++) {
		if (list_directory(argv[i], printHeader) != 0)
			status = 1;
	}
	return status;
}

static int
copy_file(const char *path)
{
	int fd = STDIN_FILENO;
	if (strcmp(path, "-") != 0) {
		fd = open(path, O_RDONLY);
		if (fd < 0) {
			print_error("cat", path);
			return 1;
		}
	}

	int status = 0;
	char buffer[COPY_BUFFER_SIZE];

	for (;;) {
		ssize_t bytesRead = read(fd, buffer, sizeof(buffer));
		if (bytesRead < 0) {
			if (errno == EINTR)
				continue;
			print_error("cat", path);
			status = 1;
			break;
		}
		if (bytesRead == 0)
			break;

		char *p = buffer;
		ssize_t bytesLeft = bytesRead;
		while (bytesLeft > 0) {
			ssize_t written = write(STDOUT_FILENO, p, (size_t)bytesLeft);
			if (written < 0) {
				if (errno == EINTR)
					continue;
				print_error("cat", "запись в stdout");
				status = 1;
				bytesLeft = 0;
				break;
			}
			p += written;
			bytesLeft -= written;
		}
		if (status != 0)
			break;
	}

	if (fd != STDIN_FILENO)
		close(fd);
	return status;
}

static int
command_cat(int argc, char *argv[])
{
	if (argc == 1)
		return copy_file("-");

	int status = 0;
	for (int i = 1; i < argc; i++) {
		if (copy_file(argv[i]) != 0)
			status = 1;
	}
	return status;
}

static int
command_help(void)
{
	printf("Встроенные команды:\n"
		"  cd [каталог]        сменить текущий каталог\n"
		"  ls [путь...]        показать содержимое каталога\n"
		"  cat [файл...]       вывести файлы (без аргументов — stdin)\n"
		"  pwd                 показать текущий каталог\n"
		"  help                эта справка\n"
		"  exit [код]          выйти из оболочки\n"
		"Остальные программы запускаются из PATH.\n");
	return 0;
}

static int
run_external(int argc, char *argv[])
{
	(void)argc;

	fflush(stdout);
	fflush(stderr);

	pid_t pid = -1;
	int spawnError = posix_spawnp(&pid, argv[0], NULL, NULL, argv,
		environ);
	if (spawnError != 0) {
		fprintf(stderr, "vantra-shell: %s: %s\n", argv[0],
			strerror(spawnError));
		return 127;
	}

	int status = 0;
	pid_t waited;
	do {
		waited = waitpid(pid, &status, 0);
	} while (waited < 0 && errno == EINTR);

	if (waited < 0) {
		print_error("waitpid", argv[0]);
		return 126;
	}
	if (WIFEXITED(status))
		return WEXITSTATUS(status);
	if (WIFSIGNALED(status))
		return 128 + WTERMSIG(status);
	return 1;
}

static int
run_command(int argc, char *argv[], int *exitRequested)
{
	if (argc == 0)
		return last_status;

	if (strcmp(argv[0], "cd") == 0)
		return command_cd(argc, argv);
	if (strcmp(argv[0], "ls") == 0)
		return command_ls(argc, argv);
	if (strcmp(argv[0], "cat") == 0)
		return command_cat(argc, argv);
	if (strcmp(argv[0], "pwd") == 0)
		return command_pwd(argc, argv);
	if (strcmp(argv[0], "help") == 0)
		return command_help();
	if (strcmp(argv[0], "exit") == 0) {
		if (argc > 2) {
			fprintf(stderr, "использование: exit [код]\n");
			return 2;
		}
		int code = last_status;
		if (argc == 2) {
			char *end = NULL;
			long value = strtol(argv[1], &end, 10);
			if (end == argv[1] || *end != '\0' || value < 0
				|| value > 255) {
				fprintf(stderr, "exit: неверный код возврата: %s\n",
					argv[1]);
				return 2;
			}
			code = (int)value;
		}
		*exitRequested = 1;
		return code;
	}

	return run_external(argc, argv);
}

static int
run_line(char *line, int *exitRequested)
{
	while (isspace((unsigned char)*line))
		line++;
	if (*line == '\0')
		return last_status;

	char *argv[MAX_ARGS];
	int argc = tokenize(line, argv, MAX_ARGS);
	if (argc < 0)
		return 2;

	return run_command(argc, argv, exitRequested);
}

int
main(int argc, char *argv[])
{
	if (argc > 1) {
		if (strcmp(argv[1], "-c") == 0) {
			if (argc != 3) {
				fprintf(stderr, "использование: %s -c \"команда\"\n",
					argv[0]);
				return 2;
			}
			int exitRequested = 0;
			return run_line(argv[2], &exitRequested);
		}
		if (strcmp(argv[1], "--help") == 0) {
			printf("Использование: %s [-c \"команда\"]\n", argv[0]);
			command_help();
			return 0;
		}
		if (strcmp(argv[1], "--version") == 0) {
			printf("vantra-shell 0.1\n");
			return 0;
		}
		fprintf(stderr, "неизвестный аргумент: %s\n", argv[1]);
		fprintf(stderr, "Использование: %s [-c \"команда\"]\n", argv[0]);
		return 2;
	}

	int interactive = isatty(STDIN_FILENO);
	char *line = NULL;
	size_t capacity = 0;
	int exitRequested = 0;

	while (!exitRequested) {
		if (interactive) {
			char cwd[PATH_MAX];
			if (getcwd(cwd, sizeof(cwd)) == NULL)
				strcpy(cwd, "?");
			printf("vantra:%s$ ", cwd);
			fflush(stdout);
		}

		ssize_t length = getline(&line, &capacity, stdin);
		if (length < 0) {
			if (interactive && feof(stdin))
				putchar('\n');
			break;
		}

		while (length > 0 && (line[length - 1] == '\n'
				|| line[length - 1] == '\r')) {
			line[--length] = '\0';
		}

		int status = run_line(line, &exitRequested);
		last_status = status;
	}

	free(line);
	return last_status;
}
