#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_LIVESTOCK_PROBE
#define PG_MANURE_PROBE
#define PG_FOOD_DRYING_PROBE
#include "../core/discovery_knowledge_bridge.hpp"
#include <iostream>
#include <stdexcept>

using namespace genesis;
using namespace genesis::discovery;
static void check(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
int main() {
    try {
        static_assert(tech_count==10,"exercise all currently defined discoveries");
        static_assert(stable_id(heat_drying)==10,"stable ID independent of profile");
        static_assert(stable_id(tech_count)==0,"invalid ordinal must not map");
        // Exercise every legacy mask, not just the all-known happy path.
        knowledge::Book<10> book;
        for(unsigned raw=0;raw<=legacy_mask_all;++raw) {
            const auto mask=static_cast<Mask>(raw);
            check(import_legacy(mask,book),"mask import");
            Mask encoded=0;
            check(export_legacy(book,encoded)&&encoded==mask,"exact mask parity");
            for(unsigned i=0;i<tech_count;++i) {
                const auto t=static_cast<Tech>(i);
                check(book.contains(stable_id(t))==bool(mask&tech_bit(t)),"membership parity");
                check(knows_id(mask,stable_id(t))==book.contains(stable_id(t)),"stable accessor parity");
                Mask changed=mask;
                const bool added=grant_id(changed,stable_id(t));
                check(added==!knows(mask,t)&&changed==(mask|tech_bit(t)),"stable grant parity");
            }
        }
        check(!import_legacy(static_cast<Mask>(legacy_mask_all+1),book)
              &&book.size()==10,"invalid bits must leave destination unchanged");
        Mask unchanged=tech_bit(fire);
        check(!grant_id(unchanged,0)&&!grant_id(unchanged,90000)&&unchanged==tech_bit(fire),"invalid stable grants atomic");
        check(!knows_id(unchanged,90000)&&!eligible(unchanged,static_cast<Tech>(255)),"invalid IDs fail closed");
        knowledge::Book<1> tiny;
        check(tiny.insert(100)==knowledge::Insert::added,"seed destination");
        check(!import_legacy(legacy_mask_all,tiny)&&tiny.contains(100),"capacity failure atomic");
        Mask preserved=tech_bit(fire);
        check(!export_legacy(tiny,preserved)&&preserved==tech_bit(fire),"unknown ID export atomic");
        check(tiny.insert(100)==knowledge::Insert::already_known,"duplicate in full book");
        check(tiny.insert(101)==knowledge::Insert::full&&!tiny.contains(101),"explicit full result");
        check(tiny.insert(0)==knowledge::Insert::invalid,"zero rejected");
        check(tiny.erase(100)&&!tiny.erase(100)&&tiny.size()==0,"erase exactly once");

        // Synthetic host fixture only, not a per-Pixel allocation proposal.
        knowledge::Book<3600> large;
        for(knowledge::Id id=3600;id>0;--id)
            check(large.insert(id)==knowledge::Insert::added,"large catalog membership");
        check(large.size()==3600&&large.contains(3599),"beyond legacy bitmask");
        knowledge::Id expected=1;
        for(auto id:large) check(id==expected++,"canonical sorted iteration");
        check(large.erase(1800)&&!large.contains(1800)&&large.contains(1801),"middle removal");
        check(large.insert(90000)==knowledge::Insert::added&&large.contains(90000),"ID above 16 bits");
        std::cout<<"Stable knowledge: 1024 legacy masks and 3600-entry fixture passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"Knowledge migration test failed: "<<e.what()<<'\n';
        return 1;
    }
}
