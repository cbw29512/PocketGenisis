// Heat drying shifts its legacy ordinal when other probes are omitted.
#define PG_FOOD_DRYING_PROBE
#include "../core/discovery_knowledge_bridge.hpp"
#include <iostream>
#include <stdexcept>

int main() {
    using namespace genesis;
    using namespace genesis::discovery;
    try {
        static_assert(tech_count==6,"reduced legacy profile");
        static_assert(static_cast<unsigned>(heat_drying)==5,"shifted ordinal");
        static_assert(stable_id(heat_drying)==10,"same ID as full profile");
        knowledge::Book<6> book;
        if(!import_legacy(tech_bit(heat_drying),book)||book.size()!=1||!book.contains(10))
            throw std::runtime_error("profile-specific import failed");
        if(book.insert(6)!=knowledge::Insert::added)
            throw std::runtime_error("unsupported-ID fixture");
        Mask mask=tech_bit(fire);
        if(export_legacy(book,mask)||mask!=tech_bit(fire))
            throw std::runtime_error("disabled technology silently exported");
        std::cout<<"Reduced-profile stable ID parity passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"Reduced-profile knowledge test failed: "<<e.what()<<'\n';
        return 1;
    }
}
