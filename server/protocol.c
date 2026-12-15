#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "protocol.h"

typedef struct commands{
    const char* name;
    unsigned min_args;
    unsigned max_args;
}commands;

static const commands command_list[]={
    {"GET",1,1},
    {"DEL",1,1},
    {"BEGIN",0,0},
    {"QUIT",0,0},
    {"SET",2,2},
    {"SUBSCRIBE",1,1},
    {"UNSUBSCRIBE",1,1},
    {"COMMIT",0,0},
    {"ROLLBACK",0,0},
};

void protocol_handle(const char* crt_line, session* crt_session, char* buf, size_t buf_size)
{
    char copy_line[MAX_LINE];
    snprintf(copy_line,sizeof(copy_line),"%s",crt_line);
    size_t last_n = strcspn(copy_line,"\r\n");
    copy_line[last_n] = '\0';
    unsigned nargs=0;
    char *args[MAX_ARGS];
    char *rest=NULL;
    char *token=strtok_r(copy_line," ",&rest);
    char comm[MAX_CMD];
    if(token==NULL){
        snprintf(buf,buf_size, "ERR Empty command\n");
        return;
    }
    snprintf(comm,sizeof(comm),"%s",token);
    token=strtok_r(NULL," ",&rest);
    while(token!=NULL)
    {
        if(nargs<MAX_ARGS)
        {
            args[nargs]=token;
        }
        else
        {
            snprintf(buf,buf_size,"ERR too many arguments\n");
            return;
        }
        nargs++;
        if(strcasecmp(comm,"SET")==0)
        {
            if(nargs==2)
            {
                while(*rest==' ') rest++;
                if(*rest=='\0')
                {
                    snprintf(buf,buf_size,"ERR missing value\n");
                    return;
                }
                args[nargs]=rest;
                if(strlen(args[2])>MAX_VALUE)
                {
                    snprintf(buf,buf_size,"ERR value out of bounds\n");
                    return;
                }
                break;
            }
        }
        token=strtok_r(NULL," ",&rest);
    }
    
    size_t cmd_index = sizeof(command_list)/sizeof(command_list[0]);
    size_t i;
    for(i=0;i<cmd_index;i++)
    {
        if(strcasecmp(command_list[i].name,comm)==0)
        {
            if(nargs<command_list[i].min_args)
            {
                snprintf(buf,buf_size,"ERR too few arguments\n");
                return;
            }
            if(nargs>command_list[i].max_args)
            {
                snprintf(buf,buf_size,"ERR too many arguments\n");
                return;
            }
            break;
        }
    }
    if(i==cmd_index)
    {
        snprintf(buf,buf_size,"ERR command not recognized\n");
        return;
    }

    if(strcasecmp(comm,"GET")==0 || strcasecmp(comm,"DEL")==0 || strcasecmp(comm,"SET")==0 || strcasecmp(comm,"SUBSCRIBE")==0 || strcasecmp(comm,"UNSUBSCRIBE")==0)
    {
        if(strlen(args[0])>MAX_KEY)
        {
            snprintf(buf,buf_size,"ERR key too long\n");
            return;
        }
    }
    char *end;
    if(strcasecmp(comm,"SET")==0)
    {
        long val=strtol(args[1],&end,10);
        if(!(end!=args[1] && *end=='\0' && val>=0 && val<=MAX_TTL))
        {
            snprintf(buf,buf_size,"ERR invalid TTL\n");
            return;
        }
    }

    if(strcasecmp(comm,"QUIT")==0)
    {
        crt_session->state=ST_CLOSED;
        snprintf(buf,buf_size,"OK QUIT\n");
        return;
    }
    if(strcasecmp(comm,"BEGIN")==0)
    {
        if(crt_session->state==ST_NORMAL)
        {
            crt_session->state=ST_IN_TRANSACTION;
            snprintf(buf,buf_size,"OK %s\n",comm);
            return;
        }
        if(crt_session->state==ST_IN_TRANSACTION)
        {
            snprintf(buf,buf_size,"ERR wrong command for current state\n");
            return;
        }
    }
    if(strcasecmp(comm,"COMMIT")==0 || strcasecmp(comm,"ROLLBACK")==0)
    {
        if(crt_session->state==ST_NORMAL)
        {
            snprintf(buf,buf_size,"ERR wrong command for current state\n");
            return;
        }
        if(crt_session->state==ST_IN_TRANSACTION)
        {
            crt_session->state=ST_NORMAL;
            snprintf(buf,buf_size,"OK return to ST_NORMAL\n");
            return;
        }
    }
    if(strcasecmp(comm,"GET")==0)
    {
        snprintf(buf,buf_size,"OK %s key=%s\n",comm,args[0]);
        return;
    }
    if(strcasecmp(comm,"DEL")==0 )
    {
        snprintf(buf,buf_size,"OK %s key=%s\n",comm,args[0]);
        return;
    }
    if(strcasecmp(comm,"SET")==0)
    {
        snprintf(buf,buf_size,"OK %s key=%s ttl=%s value=%s\n",comm,args[0],args[1],args[2]);
        return;
    }
    if(strcasecmp(comm,"SUBSCRIBE")==0 )
    {
        snprintf(buf,buf_size,"OK %s key=%s\n",comm,args[0]);
        return;
    }
    if(strcasecmp(comm,"UNSUBSCRIBE")==0)
    {
        snprintf(buf,buf_size,"OK %s key=%s\n",comm,args[0]);
        return;
    }

    snprintf(buf,buf_size,"ERR Internal error\n");
}