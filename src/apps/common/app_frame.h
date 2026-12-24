#ifndef APP_FRAME_H
#define APP_FRAME_H

#define APP_FRAME_OK 0
#define APP_FRAME_TIMEOUT 1
#define APP_FRAME_ABORTED 2

/* Clears only VSYNC status, never IEN/other flags. budget counts register polls,
 * not milliseconds. An interactive checkpoint must dispatch through the app's
 * own event consumer; an abort-only helper would discard its other events. */
unsigned char app_frame_wait(unsigned int budget, unsigned char (*checkpoint)(void));

/* Consume/acknowledge the next pending VSYNC; preserve deadlines crossed during
 * caller work. Counts one step per observed flag, not missed-frame totals. */
unsigned char app_frame_next(unsigned int budget,unsigned char (*checkpoint)(void));
#endif
