/******************************************************************************
 * console.h - Console                                                        *
 ******************************************************************************
 * Project      : jfyeNG                                                      *
 * Author       : Arnaud Storq (norecess@planet-d.net)                        *
 ******************************************************************************/
#ifndef _CONSOLE_
#define _CONSOLE_

/*---------------------------------------------------------------------------- GLOBAL FUNCTIONS */
RESULT ConsoleInit(void);

RESULT ConsoleAdd(const INT8 *msg, ...);

RESULT ConsoleProgressBarSet(INT32 i);

RESULT ConsoleFree(void);

/*---------------------------------------------------------------------------- END OF DECLARATION */
#endif /* _CONSOLE_ */
