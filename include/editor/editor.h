#ifndef _EDITOR_EDITOR_H
#define _EDITOR_EDITOR_H

/* Runs the editor by checking what commands were sent in the arguments. */
void run_command_from_args(int argc, char **argv);

/* Leftover relic from using ncurses earlier. I shall keep this around for now
 * because it is called by my trace_exit macro, although it is basically a
 * no-op.
 */
void clean_up(void);

#endif