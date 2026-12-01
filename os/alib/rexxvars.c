/*
 * amiga.lib: the ARexx variable interface (CheckRexxMsg, GetRexxVar and
 * SetRexxVar). Part of the Amiga SDK; see os/README.md.
 *
 * The functions open rexxsyslib.library when they are called, so the
 * program does not have to open it. GetRexxVar and SetRexxVar use the
 * public functions GetRexxVarFromMsg and SetRexxVarFromMsg, which
 * rexxsyslib.library has from V45 on (AmigaOS 3.9, 3.1.4 and 3.2).
 * With an older rexxsyslib.library they return ERR10_014 ("required
 * library not found"). CheckRexxMsg works with all versions.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <rexx/storage.h>
#include <rexx/errors.h>
#include <rexx/rxslib.h>
#include <proto/exec.h>
#include <clib/alib_protos.h>

/* The rexxsyslib.library function offsets (from os/functions/rexxsyslib.def). */
#define LVO_IsRexxMsg          (-168)
#define LVO_GetRexxVarFromMsg  (-492)
#define LVO_SetRexxVarFromMsg  (-498)

/* The first rexxsyslib.library version with Get/SetRexxVarFromMsg. */
#define RXS_VARS_VERSION 45

/* The longest value that GetRexxVarFromMsg can return, plus the NUL. */
#define VALUE_BUFFER 256

/* The longest value that an ARexx string can hold. */
#define MAX_VALUE 65535

/*
 * Call the library function at offset lvo of base, with a0, a1 and a2 in
 * the registers of the same names. Returns d0. Written in assembler below,
 * because the stubs in libamiga.a use the global RexxSysBase, which the
 * program does not have to define.
 */
LONG __alib_rexxcall(struct Library *base, LONG lvo, APTR a0, APTR a1, APTR a2);

__asm__(
    "        .text\n"
    "        .globl  __alib_rexxcall\n"
    "__alib_rexxcall:\n"
    "        movem.l %a2/%a6,-(%sp)\n"
    "        move.l  (12,%sp),%a6\n"
    "        move.l  (16,%sp),%d0\n"
    "        move.l  (20,%sp),%a0\n"
    "        move.l  (24,%sp),%a1\n"
    "        move.l  (28,%sp),%a2\n"
    "        jsr     (0,%a6,%d0.l)\n"
    "        movem.l (%sp)+,%a2/%a6\n"
    "        rts\n");

/* The value that GetRexxVar returned last. It stays valid until the next
 * GetRexxVar call. */
static UBYTE value_buffer[VALUE_BUFFER];

/*
 * Check that rexxmsg is a RexxMsg that ARexx sent: a RexxMsg (IsRexxMsg),
 * with the ARexx library base and the macro program's global data in it.
 * Use base, an open rexxsyslib.library. Returns TRUE or FALSE.
 */
static BOOL check_msg(struct Library *base, CONST struct RexxMsg *rexxmsg)
{
    if (!rexxmsg || rexxmsg->rm_LibBase != (APTR)base || !rexxmsg->rm_TaskBlock)
        return FALSE;
    return __alib_rexxcall(base, LVO_IsRexxMsg, (APTR)rexxmsg, NULL, NULL) != 0;
}

/*
 * Return TRUE if rexxmsg is a message from ARexx directly (a command
 * message of a running ARexx program). Returns FALSE if not, or if
 * rexxsyslib.library cannot be opened.
 */
BOOL CheckRexxMsg(CONST struct RexxMsg *rexxmsg)
{
    struct Library *base = OpenLibrary((CONST_STRPTR)RXSNAME, 0);
    BOOL ok;

    if (!base)
        return FALSE;
    ok = check_msg(base, rexxmsg);
    CloseLibrary(base);
    return ok;
}

/*
 * Get the value of the variable name of the ARexx program that sent
 * rexxmsg. On success, *result points to the value (a NUL-terminated
 * string that the program must not change) and the result is 0. Else the
 * result is an ARexx error code: ERR10_010 (invalid message), ERR10_014
 * (rexxsyslib.library older than V45) or the error of GetRexxVarFromMsg.
 * The value stays valid until the next GetRexxVar call. Values longer
 * than 255 characters give an error, as with GetRexxVarFromMsg.
 */
LONG GetRexxVar(CONST struct RexxMsg *rexxmsg, CONST_STRPTR name, STRPTR *result)
{
    struct Library *base = OpenLibrary((CONST_STRPTR)RXSNAME, 0);
    LONG err;

    if (!base)
        return ERR10_014;
    if (!check_msg(base, rexxmsg))
        err = ERR10_010;
    else if (base->lib_Version < RXS_VARS_VERSION)
        err = ERR10_014;
    else {
        value_buffer[0] = 0;
        err = __alib_rexxcall(base, LVO_GetRexxVarFromMsg, (APTR)name,
                              value_buffer, (APTR)rexxmsg);
        value_buffer[VALUE_BUFFER - 1] = 0;
        if (!err && result)
            *result = (STRPTR)value_buffer;
    }
    CloseLibrary(base);
    return err;
}

/*
 * Set the variable name of the ARexx program that sent rexxmsg to the
 * length characters at value (value need not end with a NUL). Returns 0,
 * or an ARexx error code: ERR10_003 (no memory), ERR10_009 (longer than
 * 65535 characters), ERR10_010 (invalid message), ERR10_014
 * (rexxsyslib.library older than V45) or the error of SetRexxVarFromMsg.
 * SetRexxVarFromMsg takes NUL-terminated values, so the value ends at its
 * first NUL character.
 */
LONG SetRexxVar(struct RexxMsg *rexxmsg, CONST_STRPTR name, CONST_STRPTR value,
                LONG length)
{
    struct Library *base = OpenLibrary((CONST_STRPTR)RXSNAME, 0);
    UBYTE *copy;
    LONG err, i;

    if (!base)
        return ERR10_014;
    if (!check_msg(base, rexxmsg))
        err = ERR10_010;
    else if (base->lib_Version < RXS_VARS_VERSION)
        err = ERR10_014;
    else if (length < 0 || length > MAX_VALUE)
        err = ERR10_009;
    else if (!(copy = AllocMem(length + 1, MEMF_PUBLIC)))
        err = ERR10_003;
    else {
        for (i = 0; i < length; i++)
            copy[i] = value[i];
        copy[length] = 0;
        err = __alib_rexxcall(base, LVO_SetRexxVarFromMsg, (APTR)name, copy,
                              rexxmsg);
        FreeMem(copy, length + 1);
    }
    CloseLibrary(base);
    return err;
}
