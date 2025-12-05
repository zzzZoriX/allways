#include "msg.h"

int ALWSDDECL make_message(message* msg, user* from, text data){
    if(!msg || !from || !data)
        return ALWSENULLARG;

    msg->data = _strdup(data);
    if(!msg->data)
        return ALWSEMALLOC;

    msg->msg_length = strlen(data);

    msg->from = from;

    return ALWSSUCC;
}

void ALWSDDECL free_message(message* msg){
    if(!msg)
        return;

    free(msg->data);

    msg->from = NULL;
    *msg = (message){"", 0};

    return;
}

int ALWSFDECL pack_message(const message* msg, text* buffer, size* buffer_size){
    if(!msg || !buffer || !buffer_size)
        return ALWSENULLARG;

    *buffer_size = calculate_msg_size(msg);
    if(*buffer_size == 0)
        return ALWSENULLARG;

    *buffer = (text)malloc(sizeof(char) * *buffer_size);
    if(!*buffer)
        return ALWSEMALLOC;

    text ptr = *buffer;

    size from_name_len = msg->from->user_name ? strlen(msg->from->user_name) : 0;
    size net_name_len = htonl(from_name_len);
    
    memcpy(ptr, &net_name_len, sizeof(net_name_len));
    
    ptr += sizeof(net_name_len);
    
    if(from_name_len > 0){
        memcpy(ptr, msg->from->user_name, from_name_len);
        ptr += from_name_len;
    }
    
    ID net_id = htonl(msg->from->id);
    
    memcpy(ptr, &net_id, sizeof(net_id));
    
    ptr += sizeof(net_id);
    
    size data_len = msg->data ? msg->msg_length : 0;
    size net_data_len = htonl((size)data_len);

    memcpy(ptr, &net_data_len, sizeof(net_data_len));
    
    ptr += sizeof(net_data_len);
    
    if (data_len > 0 && msg->data)
        memcpy(ptr, msg->data, data_len);
    
    return ALWSSUCC;
}

int ALWSFDECL unpack_message(message* msg, const text buffer, size buffer_size){
    if(!msg || !buffer)
        return ALWSENULLARG;

    msg->data = NULL;
    msg->from = NULL;
    msg->msg_length = 0;

    text ptr = buffer;
    size remaining = buffer_size;
    size net_name_length;
    
    memcpy(&net_name_length, ptr, sizeof(net_name_length));

    size name_length = ntohl(net_name_length);
    
    ptr += sizeof(net_name_length);
    remaining -= sizeof(net_name_length);

    if(remaining < name_length)
        return ALWSEUNPACKMSG;

    text name_buffer = (text)malloc(sizeof(char) * name_length + 1);
    if(!name_buffer)
        return ALWSEMALLOC;

    if(name_length > 0)
        memcpy(name_buffer, ptr, name_length);
    else{
        free(name_buffer);

        return ALWSEUNPACKMSG;
    }

    name_buffer[name_length] = '\0';

    ptr += name_length;
    remaining -= name_length;

    if(remaining < sizeof(ID)){
        free(name_buffer);

        return ALWSEUNPACKMSG;
    }

    ID net_id;

    memcpy(&net_id, ptr, sizeof(net_id));

    ID id = ntohl(net_id);

    ptr += sizeof(net_id);
    remaining -= sizeof(net_id);

    msg->from = (user*)malloc(sizeof(user));
    if(!msg->from){
        free(name_buffer);

        return ALWSEMALLOC;
    }

    msg->from->id = id;
    msg->from->user_name = _strdup(name_buffer);
    if(!msg->from->user_name){
        free(msg->from);
        free(name_buffer);

        return ALWSEMALLOC;
    }
    
    size net_data_length;

    memcpy(&net_data_length, ptr, sizeof(net_data_length));

    size data_length = ntohl(net_data_length);

    ptr += sizeof(net_data_length);
    remaining -= sizeof(net_data_length);

    if(data_length > 0){
        if(remaining < data_length){
            free(msg->from->user_name);
            free(msg->from);
            free(name_buffer);

            return ALWSEUNPACKMSG;
        }

        msg->data = (text)malloc(sizeof(char) * data_length + 1);
        if(!msg->data){
            free(msg->from->user_name);
            free(msg->from);
            free(name_buffer);

            return ALWSEMALLOC;
        }

        memcpy(msg->data, ptr, data_length);
        msg->data[data_length] = '\0';
    }
    else{
        msg->data = _strdup("");
        if(!msg->data){
            free(msg->from->user_name);
            free(msg->from);
            free(name_buffer);

            return ALWSEMALLOC;
        }
    }

    return ALWSSUCC;
}

size ALWSFDECL calculate_msg_size(const message* msg){
    if(!msg || !msg->from || !msg->data)
        return 0;

    size from_name_len = msg->from->user_name ? strlen(msg->from->user_name) : 0;
    size data_len = msg->data ? msg->msg_length : 0;
    
    return sizeof(size) +
           from_name_len +
           sizeof(int) +
           sizeof(size) +
           data_len; 
}