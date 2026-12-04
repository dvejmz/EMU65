#ifndef CPUCHANNEL_H
#define CPUCHANNEL_H

#include "channel.h"
#include "iobus.h"

/**
 * Unique channel used to relay data to and from the Cpu instance it is bound to.
 */
class CpuChannel : public Channel
{
 public:
    /**
     * @param bus IOBus to which the CpuChannel will be attached.
     * @see Channel
     */
    explicit CpuChannel(IOBus *bus);
    /**
     * @see ~Channel
     */
    ~CpuChannel() override;
    /**
     * Reads the state of the IRQ line in IOBus.
     * @return True if it is high (pending IRQ) and false if it is low (no IRQ).
     */
    bool ReadIRQLineState() const;
    /**
     * @brief Write
     * @see Channel::Write(word,byte)
     */
    void Write(word address, byte value) const override;
    /**
     * @see Channel::Read(word)
     */
    byte Read(word address) override;
 private:
    DISALLOW_COPY_AND_ASSIGN(CpuChannel);
};

#endif /* CPUCHANNEL_H */
