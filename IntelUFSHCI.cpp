#include <IOKit/IOLib.h>
#include <IOKit/pci/IOPCIDevice.h>

#define REG_CAP 0x00 // Controller Capabilities
#define REG_VER 0x08 // UFS Version
#define REG_HCE 0x34 // Host Controller Enable

class IntelUFSHCI : public IOService {
    OSDeclareDefaultStructors(IntelUFSHCI)
    typedef IOService super;
private:
    IOPCIDevice* fPci {nullptr};
    IOMemoryMap* fMap {nullptr};
    volatile uint8_t* fRegs {nullptr};

public:
    bool start(IOService* provider) override {
        if (!super::start(provider)) return false;

        fPci = OSDynamicCast(IOPCIDevice, provider);
        if (!fPci || !fPci->open(this)) return false;

        fPci->setBusMasterEnable(true);
        fPci->setMemoryEnable(true);

        fMap = fPci->mapDeviceMemoryWithIndex(0);
        if (!fMap) {
            fPci->close(this);
            return false;
        }

        fRegs = reinterpret_cast<volatile uint8_t*>(fMap->getVirtualAddress());

        uint32_t ver = OSReadLittleInt32(fRegs, REG_VER);
        uint32_t cap = OSReadLittleInt32(fRegs, REG_CAP);
        IOLog("IntelUFSHCI: Found 0x54FF! VER=0x%08x CAP=0x%08x\n", ver, cap);

        registerService();
        return true;
    }

    void stop(IOService* provider) override {
        if (fMap) { fMap->release(); fMap = nullptr; }
        if (fPci) { fPci->close(this); fPci = nullptr; }
        super::stop(provider);
    }
};

OSDefineMetaClassAndStructors(IntelUFSHCI, IOService)
