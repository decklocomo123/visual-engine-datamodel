#include "mem.hpp"


int main()
{   
    try {
        mem::open(L"RobloxPlayerBeta.exe", PROCESS_ALL_ACCESS);

        uintptr_t baseaddr = mem::get_base_address(L"RobloxPlayerBeta.exe");
        uintptr_t visualengine = mem::read<uintptr_t>(baseaddr + 0x6D7CDA0); // Visual engine
        uintptr_t fakedatamodel = mem::read<uintptr_t>(visualengine + 0x700); // Visual engine to Fake Datamodel
        uintptr_t realdatamodel = mem::read<uintptr_t>(fakedatamodel + 0x1C0);// Visual engine to Fake Datamodel to Real Datamodel

        std::cout << std::hex;
        std::cout << "BaseAddr:       0x" << baseaddr << "\n";
        std::cout << "VisualEngine:   0x" << visualengine << "\n";
        std::cout << "FakeDataModel:  0x" << fakedatamodel << "\n";
        std::cout << "RealDataModel:  0x" << realdatamodel << "\n";

        mem::close();
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        mem::close();
    }
}
