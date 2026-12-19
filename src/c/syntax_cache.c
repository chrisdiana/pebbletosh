#include "syntax_cache.h"
bool syntax_cache_update(SyntaxCache *cache,const char *source,size_t length,uint32_t generation){
 if(!cache)return false;
 if(length>SYNTAX_CACHE_MAX)length=SYNTAX_CACHE_MAX;
 if(cache->valid&&cache->generation==generation&&cache->length==length)return false;
 syntax_highlight_packed(source,length,cache->packed);
 cache->length=length;cache->generation=generation;cache->valid=true;return true;
}
uint8_t syntax_cache_get(const SyntaxCache *cache,size_t index){return cache&&cache->valid?syntax_packed_get(cache->packed,cache->length,index):SYNTAX_DEFAULT;}
