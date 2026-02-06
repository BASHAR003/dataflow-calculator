/* 046267 Computer Architecture - HW #3 */
/* Implementation (skeleton)  for the dataflow statistics calculator */

#include "dflow_calc.h"
#include <string.h>

#define ENTRY -1

typedef struct {
    int(*deps)[2] ; //each instruction can have at most 2 dependencies
    int *depth ; //the depth of each instruction
    int prog_depth ; //the depth of the whole program
    int inst_num ;
}Df_Ctx;

ProgCtx analyzeProg(const unsigned int opsLatency[], const InstInfo progTrace[], unsigned int numOfInsts) {
    if (progTrace == NULL || numOfInsts == 0)
        return PROG_CTX_NULL;

    Df_Ctx *ctx =(Df_Ctx*) malloc(sizeof (*ctx)) ;
    if(!ctx) return PROG_CTX_NULL ;
    ctx->prog_depth = 0 ;
    ctx->inst_num   = numOfInsts ;

    ctx->deps =(int (*)[2]) malloc(sizeof(*ctx->deps) * numOfInsts) ;
    ctx->depth =(int*) calloc(numOfInsts, sizeof (*ctx->depth));
    if(!ctx->deps || !ctx->depth){
        free(ctx->deps);
        free(ctx->depth) ;
        free(ctx) ;
        return PROG_CTX_NULL ;
    }
    memset(ctx->deps, 0xFF, numOfInsts * sizeof (*ctx->deps));


    // fetch the max reg num in all the program to use it after words for the dependencies for each possible reg
    int maxRegNum = 0 ;
    for (int i = 0; i < numOfInsts; ++i) {
        maxRegNum = (maxRegNum < progTrace[i].dstIdx) ? progTrace[i].dstIdx : maxRegNum ;
        maxRegNum = (maxRegNum < progTrace[i].src1Idx) ? progTrace[i].src1Idx : maxRegNum ;
        maxRegNum = (maxRegNum < progTrace[i].src2Idx) ? progTrace[i].src2Idx : maxRegNum ;
    }

    //trace the last instruction that wrote to each possible reg i n the program
    int *lastRegWriter =(int*) malloc(sizeof (int) * (maxRegNum+1)) ; //only the last writing to a register matters
    if(!lastRegWriter){
        free(ctx->deps);
        free(ctx->depth) ;
        free(ctx) ;
        return PROG_CTX_NULL ;
    }

    for (int i = 0; i < maxRegNum+1; ++i) lastRegWriter[i] = ENTRY ;// ENTRY means that there were no writings to reg i

    //check RAW dependency for each line in the code
    for (int line = 0; line < numOfInsts ; ++line) {
        //if there were any RAW --> update the deps array
        if(lastRegWriter[progTrace[line].src1Idx]!=ENTRY
            || lastRegWriter[progTrace[line].src2Idx]!=ENTRY ){
            ctx->deps[line][0] = lastRegWriter[progTrace[line].src1Idx];
            ctx->deps[line][1] = lastRegWriter[progTrace[line].src2Idx];
        }
        lastRegWriter[progTrace[line].dstIdx] = line ; //update the last writing to dst.reg to be "line" instruction
    }

    for (int line = 0; line < numOfInsts; ++line) {
        int dLat1 = ctx->deps[line][0] ;
        int dLat2 = ctx->deps[line][1] ;
        int currInstLat1 =0 , currInstLat2=0 ,currMaxLat=0 ;

        //check if the the direct dependency lines is not entry , if yes then add the latency of this line
        if(dLat1 != ENTRY)
            currInstLat1 = ctx->depth[dLat1] + opsLatency[progTrace[dLat1].opcode] ; //use the depth array to save it
        if(dLat2 != ENTRY)
            currInstLat2 = ctx->depth[dLat2] + opsLatency[progTrace[dLat2].opcode] ;

        /**     *for each instruction there are at most 2 direct deps paths, take the max between the 2 paths
                *this total computation doesnt include the line latency , only the path up to the line
                                                                                                             **/
        currMaxLat = (currInstLat1 >= currInstLat2) ? currInstLat1 : currInstLat2 ;
        ctx->depth[line] = currMaxLat ;

        //take into consideration the current node latency to compute the global depth
        if(ctx->depth[line] + opsLatency[progTrace[line].opcode] >= ctx->prog_depth)
            ctx->prog_depth = ctx->depth[line] + opsLatency[progTrace[line].opcode] ;

    }

    free(lastRegWriter) ;

    return(ProgCtx)ctx ;
}

void freeProgCtx(ProgCtx ctx) {
    if (ctx == PROG_CTX_NULL) return;
    Df_Ctx *d = (Df_Ctx*)ctx;
    free(d->deps);
    free(d->depth);
    free(d);
}

int getInstDepth(ProgCtx ctx, unsigned int inst) {
    Df_Ctx *d = (Df_Ctx*)ctx;
    if (ctx == PROG_CTX_NULL || inst >= d->inst_num) return -1;
    return d->depth[inst];
}

int getInstDeps(ProgCtx ctx, unsigned int inst, int *s1, int *s2) {
    Df_Ctx *d = (Df_Ctx*)ctx;
    if (ctx == PROG_CTX_NULL || !s1 || !s2 || inst >= d->inst_num) return -1;
    *s1 = d->deps[inst][0];
    *s2 = d->deps[inst][1];
    return 0;
}

int getProgDepth(ProgCtx ctx) {
    if (ctx == PROG_CTX_NULL) return -1;
    return ((Df_Ctx*)ctx)->prog_depth;
}

