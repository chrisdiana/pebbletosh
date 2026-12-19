/* Generated from IANA tzdata2026f; supported UTC interval2026..2037.
 * https://data.iana.org/time-zones/releases/tzdata2026f.tar.gz */
#include "world_time.h"
#include <string.h>
typedef struct { uint32_t at; int16_t offset; } Transition;
static const Transition new_york[] = {
 {1767225600u,-300},
 {1772953200u,-240},
 {1793512800u,-300},
 {1805007600u,-240},
 {1825567200u,-300},
 {1836457200u,-240},
 {1857016800u,-300},
 {1867906800u,-240},
 {1888466400u,-300},
 {1899356400u,-240},
 {1919916000u,-300},
 {1930806000u,-240},
 {1951365600u,-300},
 {1962860400u,-240},
 {1983420000u,-300},
 {1994310000u,-240},
 {2014869600u,-300},
 {2025759600u,-240},
 {2046319200u,-300},
 {2057209200u,-240},
 {2077768800u,-300},
 {2088658800u,-240},
 {2109218400u,-300},
 {2120108400u,-240},
 {2140668000u,-300}
};
static const Transition london[] = {
 {1767225600u,0},
 {1774746000u,60},
 {1792890000u,0},
 {1806195600u,60},
 {1824944400u,0},
 {1837645200u,60},
 {1856394000u,0},
 {1869094800u,60},
 {1887843600u,0},
 {1901149200u,60},
 {1919293200u,0},
 {1932598800u,60},
 {1950742800u,0},
 {1964048400u,60},
 {1982797200u,0},
 {1995498000u,60},
 {2014246800u,0},
 {2026947600u,60},
 {2045696400u,0},
 {2058397200u,60},
 {2077146000u,0},
 {2090451600u,60},
 {2108595600u,0},
 {2121901200u,60},
 {2140045200u,0}
};
static const Transition paris[] = {
 {1767225600u,60},
 {1774746000u,120},
 {1792890000u,60},
 {1806195600u,120},
 {1824944400u,60},
 {1837645200u,120},
 {1856394000u,60},
 {1869094800u,120},
 {1887843600u,60},
 {1901149200u,120},
 {1919293200u,60},
 {1932598800u,120},
 {1950742800u,60},
 {1964048400u,120},
 {1982797200u,60},
 {1995498000u,120},
 {2014246800u,60},
 {2026947600u,120},
 {2045696400u,60},
 {2058397200u,120},
 {2077146000u,60},
 {2090451600u,120},
 {2108595600u,60},
 {2121901200u,120},
 {2140045200u,60}
};
static const Transition sydney[] = {
 {1767225600u,660},
 {1775318400u,600},
 {1791043200u,660},
 {1806768000u,600},
 {1822492800u,660},
 {1838217600u,600},
 {1853942400u,660},
 {1869667200u,600},
 {1885996800u,660},
 {1901721600u,600},
 {1917446400u,660},
 {1933171200u,600},
 {1948896000u,660},
 {1964620800u,600},
 {1980345600u,660},
 {1996070400u,600},
 {2011795200u,660},
 {2027520000u,600},
 {2043244800u,660},
 {2058969600u,600},
 {2075299200u,660},
 {2091024000u,600},
 {2106748800u,660},
 {2122473600u,600},
 {2138198400u,660}
};
int wt_count(void){return 6;}
const char *wt_name(int city){static const char *names[]={"UTC","New York","London","Paris","Tokyo","Sydney"};return city>=0&&city<6?names[city]:"Unsupported";}
bool world_time(int city,time_t epoch,WorldTime *out){
 if(!out||city<0||city>=6||epoch<(time_t)WT_START||epoch>=(time_t)WT_END)return false;
 const Transition *table=0;unsigned count=0;int offset=0;
 switch(city){case 1:table=new_york;count=sizeof(new_york)/sizeof(*table);break;case 2:table=london;count=sizeof(london)/sizeof(*table);break;case 3:table=paris;count=sizeof(paris)/sizeof(*table);break;case 4:offset=540;break;case 5:table=sydney;count=sizeof(sydney)/sizeof(*table);break;}
 for(unsigned i=0;i<count&&table[i].at<=(uint32_t)epoch;i++)offset=table[i].offset;
 /* The supported interval ends18 days before signed32 overflow; adding
  * the largest city offset (11h) remains representable. */
 time_t shifted=epoch+(time_t)offset*60;
 struct tm *local=gmtime(&shifted);if(!local)return false;
 out->local=*local;out->offset_minutes=(int16_t)offset;return true;
}
