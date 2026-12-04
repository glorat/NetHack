/* NetHack 5.0	nhwebfx.c */
/* Copyright (c) Kevin Tam, 2026.                                 */
/* NetHack may be freely redistributed.  See license for details. */

/* the buffer behind NHWEB_FX(), see nhwebfx.h */

#include "hack.h"
#include <emscripten.h>

/* each record: type, its length in ints, the turn, then its fields */
#define NHWEB_FX_HEADER 3

static int fxbuf[16384];
static int fxlen;

#define NHWEB_FX_FIELD_TEXT(name, kind) " " #name ":" #kind
#define NHWEB_FX_EVENT_TEXT(name, fields) #name fields "\n"
static const char schema[] =
    NHWEB_FX_EVENTS(NHWEB_FX_EVENT_TEXT, NHWEB_FX_FIELD_TEXT);

EMSCRIPTEN_KEEPALIVE const char *nhweb_fx_schema(void);

/* one line per event type, in type order from 1: its name, then each
   field's name:kind */
const char *
nhweb_fx_schema(void)
{
    return schema;
}

void
nhweb_fx_raise(int type, const int *fields, int n)
{
    if (fxlen + NHWEB_FX_HEADER + n > SIZE(fxbuf))
        nhweb_fx_flush();
    fxbuf[fxlen++] = type;
    fxbuf[fxlen++] = NHWEB_FX_HEADER + n;
    fxbuf[fxlen++] = (int) svm.moves;
    (void) memcpy(&fxbuf[fxlen], fields, n * sizeof *fields);
    fxlen += n;
}

int nhweb_hero_adtyp;
long nhweb_hero_adtyp_turn;

void
nhweb_fx_flush(void)
{
    if (!fxlen)
        return;
    shim_fx_events(fxbuf, fxlen);
    fxlen = 0;
}
