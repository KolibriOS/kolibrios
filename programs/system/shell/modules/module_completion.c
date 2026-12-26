
/// ===========================================================
/// Tab completion of command names and file names.
/// ===========================================================

/// the candidates live in an array in static storage, so the number stays sane
#define COMPLETION_MAX_CANDIDATES 512
#define COMPLETION_MAX_DIR_BUFS   4

/// the width console.obj wraps its lines at; it is fixed at con_init, so the
/// shell has to break the list itself to keep a name from being split in half
#define COMPLETION_LIST_WIDTH     80

/// what completion_scan_dir() should collect from a folder
#define COMPLETION_ANY            0
#define COMPLETION_FILES          1
#define COMPLETION_DIRS           2

/// what a candidate is: the variant list starts a new line wherever the kind
/// changes, so the commands, the folders and the files are each printed on
/// their own line - a command and a file are both "not a folder", yet they
/// must not share a line
#define COMPLETION_KIND_CMD       0
#define COMPLETION_KIND_DIR       1
#define COMPLETION_KIND_FILE      2

/// a cp866 name in a sysfn 70.1 folder block takes at most this many bytes
#define COMPLETION_ENTRY_NAME_LEN 264
/// the cp866 folder block itself plus its name
#define COMPLETION_ENTRY_SIZE \
	(sizeof(ksys_bdfe_t) + COMPLETION_ENTRY_NAME_LEN)

/// ===========================================================

typedef struct
{
	const char *name;
	char        kind; // one of COMPLETION_KIND_*
} completion_candidate_t;

typedef struct
{
	completion_candidate_t list[COMPLETION_MAX_CANDIDATES];
	const char *prefix;
	int         num;
	ksys_readdir_buff_t *dir_buf[COMPLETION_MAX_DIR_BUFS];
	int         dir_buf_num;
	char        truncated; // the list would not fit, some names are missing
} completion_t;

/// ===========================================================

static char completion_fold(char c)
/// folds the case of ASCII and cp866 cyrillic characters
{
	unsigned char u = (unsigned char)c;

	if ((u >= 'A') && (u <= 'Z'))
		return u + 0x20;
	if ((u >= 0x80) && (u <= 0x8F))
		return u + 0x20;
	if ((u >= 0x90) && (u <= 0x9F))
		return u + 0x50;
	if (0xF0 == u)
		return 0xF1;

	return c;
}

/// ===========================================================

static int completion_matches(const char *name, const char *prefix)
/// does name[] begin with prefix[]? the case is ignored
{
	while (*prefix)
	{
		if ('\0' == *name)
		{
			return FALSE;
		}
		if (completion_fold(*name) != completion_fold(*prefix))
		{
			return FALSE;
		}

		name++;
		prefix++;
	}

	return TRUE;
}

/// ===========================================================

static int completion_is_dir(const completion_candidate_t *item)
{
	return COMPLETION_KIND_DIR == item->kind;
}

/// ===========================================================

static unsigned completion_common_len(completion_t *c)
/// the length of the beginning that every candidate of c[] shares
{
	unsigned len = strlen(c->list[0].name);
	unsigned j;
	int i;

	for (i = 1; i < c->num; i++)
	{
		const char *a = c->list[0].name;
		const char *b = c->list[i].name;

		for (j = 0; (j < len) && b[j]; j++)
		{
			if (completion_fold(a[j]) != completion_fold(b[j]))
			{
				break;
			}
		}

		if (j < len)
		{
			len = j; // the shortest name decides
		}
	}

	return len;
}

/// ===========================================================

static int completion_same(const char *a, const char *b)
/// are the two names the same? the case is ignored, like in completion_matches()
{
	while (*a && *b)
	{
		if (completion_fold(*a) != completion_fold(*b))
		{
			return FALSE;
		}

		a++;
		b++;
	}

	return (!*a && !*b);
}

/// ===========================================================

static void completion_add(completion_t *c, const char *name, int kind)
{
	int i;

	if (!completion_matches(name, c->prefix))
		return;

	for (i = 0; i < c->num; i++) // the same name can come from two places
	{
		if (completion_same(c->list[i].name, name))
		{
			return;
		}
	}

	if (c->num >= COMPLETION_MAX_CANDIDATES)
	{
		c->truncated = TRUE; // the list must not look complete when it is not
		return;
	}

	c->list[c->num].name = name;
	c->list[c->num].kind = kind;
	c->num++;
}

/// ===========================================================

static void completion_sort(completion_t *c)
/// groups the candidates by kind: commands, folders, files
{
	completion_candidate_t item;
	int i, j;

	for (i = 1; i < c->num; i++)
	{
		item = c->list[i];
		j = i - 1;

		while ((j >= 0) && (c->list[j].kind > item.kind))
		{
			c->list[j + 1] = c->list[j];
			j--;
		}

		c->list[j + 1] = item;
	}
}

/// ===========================================================

static void completion_scan_dir(completion_t *c, const char *dir, int kind)
/// adds every entry of dir[] that begins with c->prefix and is of the wanted kind
{
	ksys_readdir_buff_t *data;
	ksys_bdfe_t *entry;
	unsigned num_of_file, placed, i;
	char *name;
	int result, is_dir;

	if (c->dir_buf_num >= COMPLETION_MAX_DIR_BUFS)
	{
		return;
	}
	if (c->num >= COMPLETION_MAX_CANDIDATES)
	{
		return;
	}

	if (!strcmp(dir, "/") && (COMPLETION_FILES != kind))
	{
		completion_add(c, "sys", COMPLETION_KIND_DIR);
		if (dir_check("/kolibrios"))
		{
			completion_add(c, "kolibrios", COMPLETION_KIND_DIR);
		}
	}

	// the libc opendir() returns UTF-8 names, while the shell works in cp866,
	// so ask the system call wrapper for the cp866 ones directly
	data = malloc(sizeof(ksys_readdir_buff_t) + COMPLETION_ENTRY_SIZE * 2);
	if (!data)
	{
		return;
	}

	result = _ksys_read_dir(dir, 0, KSYS_FILE_CP866, 2, data).status;
	if ((KSYS_FS_ERR_SUCCESS != result) && (KSYS_FS_ERR_EOF != result))
	{
		free(data);
		return;
	}

	num_of_file = data->num_of_files;
	free(data);

	if (!num_of_file)
	{
		return;
	}

	data = malloc(sizeof(ksys_readdir_buff_t) + COMPLETION_ENTRY_SIZE * num_of_file);
	if (!data)
	{
		return;
	}

	result = _ksys_read_dir(dir, 0, KSYS_FILE_CP866, num_of_file, data).status;
	if ((KSYS_FS_ERR_SUCCESS != result) && (KSYS_FS_ERR_EOF != result))
	{
		free(data);
		return;
	}

	placed = data->blocks; // the folder could change between the two calls
	if (placed > num_of_file)
	{
		placed = num_of_file;
	}

	for (i = 0; i < placed; i++)
	{
		entry = (ksys_bdfe_t *)((char *)data->files + COMPLETION_ENTRY_SIZE * i);
		name = entry->name;

		if ('.' == name[0])
		{
			if (('\0' == name[1]) || (('.' == name[1]) && ('\0' == name[2])))
			{
				continue; // "." and ".." are of no use here
			}
		}

		is_dir = (0x10 == (entry->attributes & 0x10)) || (8 == (entry->attributes & 8));

		if ((COMPLETION_DIRS == kind) && !is_dir)
		{
			continue;
		}
		if ((COMPLETION_FILES == kind) && is_dir)
		{
			continue;
		}

		completion_add(c, name, is_dir ? COMPLETION_KIND_DIR : COMPLETION_KIND_FILE);
	}

	c->dir_buf[c->dir_buf_num] = data; // candidates point into the buffer, keep it alive
	c->dir_buf_num++;
}

/// ===========================================================

/// the builtins whose parameter is a folder and nothing else: ls lists a folder,
/// rmdir removes one, mkdir creates the folders of a path and cd enters one; a
/// file among the variants is a trap for them, as the command refuses it
static const char *completion_dir_only_cmds[] = {
	"cd",
	"ls",
	"mkdir",
	"rmdir",
};

#define COMPLETION_DIR_ONLY_NUM \
	(sizeof(completion_dir_only_cmds) / sizeof(completion_dir_only_cmds[0]))

static int completion_name_is(const char *word, unsigned len, const char *name)
/// is the word of len characters at word[] the name[]? the case is ignored,
/// like in the rest of the completion
{
	unsigned i;

	for (i = 0; i < len; i++)
	{
		if ('\0' == name[i])
		{
			return FALSE;
		}
		if (completion_fold(word[i]) != completion_fold(name[i]))
		{
			return FALSE;
		}
	}

	return ('\0' == name[i]);
}

/// ===========================================================

static int completion_dir_only(const char *line)
/// does the command that line[] begins with take folders only?
{
	const char *begin = line; // the line may begin with a space or two
	unsigned len = 0, i;

	while (iswhite(*begin))
	{
		begin++;
	}

	while (begin[len] && !iswhite(begin[len]))
	{
		len++;
	}

	for (i = 0; i < (unsigned)COMPLETION_DIR_ONLY_NUM; i++)
	{
		if (completion_name_is(begin, len, completion_dir_only_cmds[i]))
		{
			return TRUE;
		}
	}

	return FALSE;
}

/// ===========================================================

void complete_command_line(unsigned *cmdLen, unsigned *cmdPos)
/// completes the word before the cursor, called on Tab
{
	// the shell's stack is short: this structure is 4 KB, and on the stack it
	// reached the globals that follow the program's own data
	static completion_t c;
	static char word[FILENAME_MAX];
	static char dir_abs[FILENAME_MAX];
	char *slash;
	char *prefix;
	const char *name;
	unsigned word_start, word_len, prefix_len, name_len, old_len, old_pos, i;
	unsigned col, item_len;
	int command_word;
	int kind;

	c.num = 0;
	c.dir_buf_num = 0;
	c.truncated = FALSE;

	if ((*cmdPos < *cmdLen) && !iswhite(CMD[*cmdPos]))
	{
		return; // the cursor is inside a word, replacing its beginning would spoil it
	}

	word_start = *cmdPos;
	while ((word_start > 0) && !iswhite(CMD[word_start - 1]))
	{
		word_start--;
	}

	word_len = *cmdPos - word_start;
	if (word_len >= sizeof(word))
	{
		return; // too long to be a name anyway
	}

	memcpy(word, CMD + word_start, word_len);
	word[word_len] = '\0';

	// split the word in two: the folder to look in and the beginning of a name
	slash = strrchr(word, '/');
	prefix = word;

	if (slash)
	{
		prefix = slash + 1;
		*slash = '\0';

		if (!word[0])
		{
			strcpy(dir_abs, "/");
		}
		else if ('/' == word[0])
		{
			strcpy(dir_abs, word);
		}
		else
		{
			if (strlen(cur_dir) + strlen(word) + 2 > sizeof(dir_abs))
				return;
			strcpy(dir_abs, cur_dir);
			if ((!dir_abs[0]) || ('/' != dir_abs[strlen(dir_abs) - 1]))
				strcat(dir_abs, "/");
			strcat(dir_abs, word);
		}
	}
	else
		strcpy(dir_abs, cur_dir);

	prefix_len = strlen(prefix);
	c.prefix = prefix;

	command_word = (0 == word_start);

	if (command_word && !slash)
	{
		// a command is a builtin, an alias or a program; the programs are looked
		// for on the virtual disk and in the current folder, while the folders
		// come from the current one only - they are of use for "cd"
		for (i = 0; i < (unsigned)NUM_OF_CMD; i++)
		{
			completion_add(&c, COMMANDS[i].name, COMPLETION_KIND_CMD);
		}

		if (ALIASES)
		{

			for (i = 0; i < ALIAS_NUM; i++)
			{
				completion_add(&c, ALIASES + 256 * i, COMPLETION_KIND_CMD);
			}
		}

		completion_scan_dir(&c, cur_dir, COMPLETION_DIRS);
		completion_scan_dir(&c, "/sys", COMPLETION_FILES);
		completion_scan_dir(&c, cur_dir, COMPLETION_FILES);
	}
	else
	{
		// the folders are all that such a command can use, a file among the
		// variants would only be refused by it
		kind = completion_dir_only(CMD) ? COMPLETION_DIRS : COMPLETION_ANY;
		completion_scan_dir(&c, dir_abs, kind);
	}

	completion_sort(&c);

	name = (1 == c.num) ? c.list[0].name : "";
	name_len = strlen(name);

	if ((1 == c.num) &&
		(*cmdLen - prefix_len + name_len + ((*cmdPos == *cmdLen) ? 1 : 0) <= CMD_MAX_LEN))
	{
		old_len = *cmdLen;
		old_pos = *cmdPos;

		// put the full name in place of the typed beginning of it
		for (i = old_pos - prefix_len; i + prefix_len <= old_len; i++)
			CMD[i] = CMD[i + prefix_len];

		*cmdLen -= prefix_len;
		*cmdPos -= prefix_len;

		insert_string(CMD, *cmdPos, name);

		*cmdLen += name_len;
		*cmdPos += name_len;

		if (*cmdPos == *cmdLen) // nothing after the cursor, so add a separator
		{
			insert_string(CMD, *cmdPos, completion_is_dir(&c.list[0]) ? "/" : " ");
			(*cmdLen)++;
			(*cmdPos)++;
		}

		// erase the old line and print the new one
		for (i = old_pos; i > 0; i--)
		{
			printf("%c %c", 8, 8);
		}

		for (i = old_pos; i < old_len; i++)
		{
			printf(" ");
		}

		for (i = old_pos; i < old_len; i++)
		{
			printf("%c", 8);
		}

		printf("%s", CMD);

		for (i = *cmdLen - *cmdPos; i > 0; i--)
		{
			printf("%c", 8);
		}
	}
	else if (c.num > 1)
	{
		// extend the typed beginning to the start that all the variants share,
		// the way bash does; the line is printed again below, nothing to redraw
		name_len = completion_common_len(&c);

		if ((name_len > prefix_len) && (*cmdLen - prefix_len + name_len <= CMD_MAX_LEN))
		{
			for (i = *cmdPos - prefix_len; i + prefix_len <= *cmdLen; i++)
			{
				CMD[i] = CMD[i + prefix_len];
			}

			*cmdLen -= prefix_len;
			*cmdPos -= prefix_len;

			memmove(CMD + *cmdPos + name_len, CMD + *cmdPos, *cmdLen - *cmdPos + 1);
			memcpy(CMD + *cmdPos, c.list[0].name, name_len);

			*cmdLen += name_len;
			*cmdPos += name_len;
		}

		// print the variants, then the prompt with the line again
		printf("\n\r");

		col = 0;

		for (i = 0; i < (unsigned)c.num; i++)
		{
			item_len = strlen(c.list[i].name) + (completion_is_dir(&c.list[i]) ? 1 : 0);

			if (i > 0)
			{
				if (c.list[i].kind != c.list[i - 1].kind)
				{
					printf("\n\r"); // a command and a file are both not a folder,
					col = 0;		// yet they get a line of their own as well
				}
				else if (col + 1 + item_len > COMPLETION_LIST_WIDTH)
				{
					printf("\n\r"); // the console splits a name in half itself,
					col = 0;		// exactly at the last column it has
				}
				else
				{
					printf(" ");
					col++;
				}
			}

			if (completion_is_dir(&c.list[i]))
			{
				printf("\033[0;36m"); // set cyan for folder
			}

			printf("%s", c.list[i].name);
			if (completion_is_dir(&c.list[i]))
			{
				printf("/");
			}

			if (completion_is_dir(&c.list[i]))
			{
				printf("\033[0m"); // is had been set, reset
			}

			col += item_len;
		}

		printf("\n\r"); // the list ends here, whatever the last entry was
		if (c.truncated)
		{
			printf(COMPLETION_LIST_TRUNCATED);
		}

		printf(PROMPT);
		printf("%s", CMD);

		for (i = *cmdLen - *cmdPos; i > 0; i--)
		{
			printf("%c", 8);
		}
	}

	for (i = 0; i < (unsigned)c.dir_buf_num; i++)
	{
		free(c.dir_buf[i]);
	}
}
