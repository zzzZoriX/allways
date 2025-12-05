#include "user.h"

int ALWSDDECL registration(user_data* user, const text name, const ID id){
    if(!user || !name)
        return ALWSENULLARG;

    user->user_name = _strdup(name);
    if(!user->user_name)
        return ALWSEMALLOC;

    user->id = id;

    // creating a user data file
/*
    TODO:
    Add future to select file path by user
*/
    FILE* fpud = fopen(name, "wb");
    if(!fpud)
        return ALWSEFOPEN;

    size count = fwrite(&user->id, sizeof(ID), 1, fpud);
    if(count != 1){
        fclose(fpud);
        return ALWSEFWRITE;
    }

    size name_len = strlen(user->user_name);
    count = fwrite(&name_len, sizeof(size), 1, fpud);
    if(count != 1){
        fclose(fpud);
        return ALWSEFWRITE;
    }

    count = fwrite(user->user_name, sizeof(char), name_len, fpud);
    if(count != name_len){
        fclose(fpud);
        return ALWSEFWRITE;
    }


    fclose(fpud);

    return ALWSSUCC;
}

int ALWSDDECL autorization(user_data* user, const text path){
    if(!path || !user)
        return ALWSENULLARG;

    size name_len;
    FILE* fpud = fopen(path, "rb");
    if(!fpud)
        return ALWSEFOPEN;

    size count = fread(&user->id, sizeof(ID), 1, fpud);
    if(count != 1){
        fclose(fpud);
        return ALWSEFREAD;
    }

    count = fread(&name_len, sizeof(size), 1, fpud);
    if(count != 1){
        fclose(fpud);
        return ALWSEFREAD;
    }

    user->user_name = (text)malloc(sizeof(char) * name_len);
    if(!user->user_name){
        fclose(fpud);
        return ALWSEMALLOC;
    }

    count = fread(user->user_name, sizeof(char), name_len, fpud);
    if(count != name_len){
        fclose(fpud);
        free(user->user_name);
        return ALWSEFREAD;
    }

    user->user_name[name_len] = '\0';


    fclose(fpud);
     
    return ALWSSUCC;
}

int ALWSDDECL free_user(user_data* user){
    if(!user)
        return ALWSENULLARG;

    user->id = 0;

    free(user->user_name);

    *user = (user_data){"", -1};

    return ALWSSUCC;
}