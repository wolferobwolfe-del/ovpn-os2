/* dlfcn.h - loading plug-in DLLs, for OS/2.  Implemented in ovpn_os2.c */
#ifndef OVPN_OS2_DLFCN_H
#define OVPN_OS2_DLFCN_H
#define RTLD_NOW 2
void *dlopen(const char *file, int mode);
void *dlsym(void *handle, const char *name);    /* finds name or _name */
int dlclose(void *handle);
const char *dlerror(void);
#endif
