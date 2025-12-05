#ifndef USER_H
#define USER_H

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "../alwsdefs.h"

typedef struct 
user {
    text        user_name;
    ID          id;
} user, user_struct, user_data; 


int ALWSDDECL  registration(
    user_data*      user,
    const text      name,
    const ID   id
);

int ALWSDDECL  autorization(
    user_data*      user,
    const text      path
);

int ALWSDDECL   free_user(
    user_data*      user
);


#define EMPTY_USER  {"", -1}

#endif // USER_H