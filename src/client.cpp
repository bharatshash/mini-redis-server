#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <string>
#include <vector>


static void msg(const char *msg) {
    fprintf(stderr, "%s\n", msg);
}

static void die(const char *msg) {
    int err = errno;
    fprintf(stderr, "[%d] %s\n", err, msg);
    abort();
}

const size_t k_max_msg = 4096;

static int32_t read_full(int fd, uint8_t *buf, size_t n){

	while(n>0){
		ssize_t rv = read(fd,buf,n);

		if(rv<=0){
			return -1;
		}

		assert((size_t)rv <=n);
		n-= (size_t)rv;

		buf+=rv;
	}

	return 0;
}

static int32_t write_all(int fd, const char *buf,size_t n){

	while(n>0){
		ssize_t rv = write(fd,buf,n);
		if(rv<=0){
			return -1;
		}
		assert((size_t)rv<=n);
		n-=(size_t)rv;

		buf+=rv;

	}
	return 0;
}

//Struct
struct Buffer{
    uint8_t *begin = nullptr;
    uint8_t *end = nullptr;
    uint8_t *data_begin = nullptr;
    uint8_t *data_end = nullptr;
};

static void ensure_space(struct Buffer *buf,size_t n){

    size_t tail_space = buf->end - buf->data_end;

    if(tail_space >= n ){
        return;
    }

    size_t data_space = buf->data_end - buf->data_begin;
    size_t total_space = (buf->data_begin - buf->begin) + tail_space;

    if(total_space >= n){
        memmove(buf->begin,buf->data_begin,data_space);
        buf->data_begin = buf->begin;
        buf->data_end = buf->begin + n;
    }else{
        size_t old_cap = buf->end - buf->begin;
        size_t new_cap = std::max(2*old_cap, data_space+n);

        uint8_t* new_begin = new uint8_t[new_cap];

        if(data_space>0){
            memcpy(new_begin,buf->data_begin, data_space);
        }

        delete[] buf->begin;
        buf->begin = new_begin;
        buf->data_begin = new_begin;
        buf->data_end = buf->data_begin + data_space;
        buf->end = buf->begin + new_cap;
    }


    

}
static void buf_append(struct Buffer *buf, const uint8_t *data, size_t n){
    // v.insert(v.end(), data, data+n);
    
    if(n==0)
    return;

    ensure_space(buf,n);
    memcpy(buf->data_end,data,n);
    buf->data_end+=n;
}

static void buf_consume(struct Buffer *buf, size_t n){
    buf->data_begin +=n;
}

static int32_t send_req(int fd, const uint8_t *text, size_t len){

    if(len > k_max_msg){
        return -1;
    }

    // std::vector<uint8_t>wbuf;

    Buffer wbuf = {};
    
    buf_append(&wbuf,(const uint8_t*)&len,4);
    buf_append(&wbuf,text,len);
    int err = write_all(fd,(const char *)wbuf.data_begin,(wbuf.data_end-wbuf.data_begin));
    delete[] wbuf.begin;

    return err;

}

static int32_t read_res(int fd){
    
    std::vector<uint8_t> rbuf;
    rbuf.resize(4);

    errno = 0;
    int32_t err = read_full(fd,&rbuf[0],4);

   if(err){
        msg(errno==0?"EOF":"read() error");
        return err;
    }

    uint32_t len =0;
    memcpy(&len,rbuf.data(),4);
    if(len > k_max_msg){
        msg("too long");
        return -1;
    }

     rbuf.resize(4+len);

    err = read_full(fd,&rbuf[4],len);
    if(err){
        msg("read() error");
        return err;
    }

    printf("len:%u data:%.*s\n", len, len < 100 ? len : 100, &rbuf[4]);
    return 0;
    
}

// static int32_t query(int fd, const char *text){

//     uint32_t len = (uint32_t)strlen(text);
//     if(len > k_max_msg){
//         return -1;
//     }

//     char wbuf[4 + k_max_msg];
//     memcpy(wbuf,&len,4);
//     memcpy(&wbuf[4],text,len);

//     if(int32_t err = write_all(fd,wbuf, 4 + len)){
//         return err;
//     }

//     //4 Bytes header
//     char rbuf[4 + k_max_msg];
//     errno = 0;

//     int32_t err = read_full(fd,rbuf,4);

//     if(err){
//         msg(errno==0?"EOF":"read() error");
//         return err;
//     }

//     memcpy(&len,rbuf,4);
//     if(len > k_max_msg){
//         msg("too long");
//         return -1;
//     }
   

// }

int main(){

	int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        die("socket()");
    }

    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = ntohs(45678);
    addr.sin_addr.s_addr = ntohl(INADDR_LOOPBACK);  // 127.0.0.1
    int rv = connect(fd, (const struct sockaddr *)&addr, sizeof(addr));
    if (rv) {
        die("connect");
    }

    //Mu;tiple Pipelined Requests
    std::vector<std::string> query_list = {"hello1", "hello2", "hello3",std::string(k_max_msg, 'A'),"hello5"};

    for(const std::string &query:query_list){
        int32_t err = send_req(fd, (uint8_t *)query.data(),query.size());
        if(err){
            goto L_DONE;
        }
    }

    for (size_t i = 0; i < query_list.size(); ++i) {
        int32_t err = read_res(fd);
        if (err) {
            goto L_DONE;
        }
    }


    L_DONE:
        close(fd);
        return 0;
}
