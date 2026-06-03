#include <stdio.h>
#include <string.h>

#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *);

int main(int argc, char *argv[])
{
    if(argc < 3)
    {
        printf("Usage:\n");
        printf("./a.out -e beautiful.bmp secret.txt stego.bmp\n");
        printf("./a.out -d stego.bmp\n");

        return 0;
    }

    OperationType ret;

    ret = check_operation_type(argv[1]);

    if(ret == e_encode)
    {
        EncodeInfo encInfo;

        if(read_and_validate_encode_args(argv,
                                         &encInfo) == e_success)
        {
            if(do_encoding(&encInfo) == e_success)
            {
                printf("INFO : Encoding Completed Successfully\n");
            }
            else
            {
                printf("ERROR : Encoding Failed\n");
            }
        }
        else
        {
            printf("ERROR : Read and Validate Failed\n");
        }
    }
    else if(ret == e_decode)
    {
        DecodeInfo decInfo;

        if(read_and_validate_decode_args(argv,
                                         &decInfo) == e_success)
        {
            if(do_decoding(&decInfo) == e_success)
            {
                printf("INFO : Decoding Completed Successfully\n");
            }
            else
            {
                printf("ERROR : Decoding Failed\n");
            }
        }
        else
        {
            printf("ERROR : Read and Validate Failed\n");
        }
    }
    else
    {
        printf("Unsupported Operation\n");
    }

    return 0;
}

OperationType check_operation_type(char *symbol)
{
    if(strcmp(symbol, "-e") == 0)
    {
        return e_encode;
    }
    else if(strcmp(symbol, "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}