/* Test-only Xdnd v5 source. Give it a target XID, root coordinates and a URI list. */
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Display *d;
static Window dest, src;
#define ATOM(name) XInternAtom(d, name, False)

static void message(const char *name, long flags, long value, long action)
{
    XEvent e = {.xclient = {.type = ClientMessage, .display = d, .window = dest,
                            .message_type = ATOM(name), .format = 32,
                            .data.l = {src, flags, value, CurrentTime, action}}};
    XSendEvent(d, dest, False, NoEventMask, &e);
}

int main(int argc, char **argv)
{
    if (argc != 5 || !(d = XOpenDisplay(NULL)))
        return 2;
    dest = strtoul(argv[1], NULL, 0);
    src = XCreateSimpleWindow(d, DefaultRootWindow(d), 0, 0, 1, 1, 0, 0, 0);
    Atom selection = ATOM("XdndSelection"), files = ATOM("text/uri-list"), copy = ATOM("XdndActionCopy");
    Atom type;
    int format;
    unsigned long count, left;
    unsigned char *value;
    if (XGetWindowProperty(d, dest, ATOM("XdndAware"), 0, 1, False, XA_ATOM, &type, &format,
                           &count, &left, &value) || format != 32 || count != 1 || *(long *)value != 5)
        return 2;
    XFree(value);
    XSetSelectionOwner(d, selection, src, CurrentTime);
    message("XdndEnter", 5L << 24, files, None);
    message("XdndPosition", 0, (atoi(argv[2]) << 16) | atoi(argv[3]), copy);
    for (;;) {
        XEvent e;
        XNextEvent(d, &e);
        if (e.type == SelectionRequest) {
            XSelectionRequestEvent *r = &e.xselectionrequest;
            if (r->selection != selection)
                return 2;
            if (r->target == ATOM("TARGETS"))
                XChangeProperty(d, r->requestor, r->property, XA_ATOM, 32, PropModeReplace,
                                (unsigned char *)&files, 1);
            else if (r->target == files)
                XChangeProperty(d, r->requestor, r->property, files, 8, PropModeReplace,
                                (unsigned char *)argv[4], strlen(argv[4]));
            else
                r->property = None;
            XEvent reply = {.xselection = {.type = SelectionNotify, .display = d, .requestor = r->requestor,
                                           .target = r->target, .property = r->property, .selection = selection,
                                           .time = r->time}};
            XSendEvent(d, r->requestor, False, NoEventMask, &reply);
        } else if (e.type == ClientMessage && e.xclient.data.l[0] == dest) {
            long *a = e.xclient.data.l;
            if (e.xclient.message_type == ATOM("XdndStatus")) {
                if (!(a[1] & 1) || a[4] != copy)
                    return 3;
                message("XdndDrop", 0, CurrentTime, None);
            } else if (e.xclient.message_type == ATOM("XdndFinished")) {
                if (!a[1] && !a[2])
                    return 1;
                return a[1] == 1 && a[2] == copy ? 0 : 4;
            }
        }
    }
}
