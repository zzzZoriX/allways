#ifndef ALWSDEF
#define ALWSDEF

#define ALWSDDECL   _stdcall
#define ALWSFDECL   _fastcall
#define ALWSCDECL   _cdecl

typedef unsigned long long      size;
typedef int                     ID,
                                status;
typedef char*                   text;

#define ALWSSUCC        0
#define ALWSEMALLOC     -2
#define ALWSENULLARG    -10
#define ALWSEWCHOISE    -11
#define ALWSECANTCTHRD  -12
#define ALWSEFOPEN      -20
#define ALWSEFREAD      -21
#define ALWSEFWRITE     -22
#define ALWSETFEWARGS   -30
#define ALWSECANTCONN   -40
#define ALWSEINVALIP    -41
#define ALWSECCSOCKET   -42
#define ALWSECANTBIND   -43
#define ALWSECANTLISTN  -44
#define ALWSESENDMSG    -50
#define ALWSEREADMSG    -51
#define ALWSEUNPACKMSG  -52

#define ALWSMAXMSGSIZE  1024
#define ALWSMAXUNAMELEN 30

#endif // ALWSDEF