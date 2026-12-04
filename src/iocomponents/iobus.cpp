#include "../../include/iocomponents/iobus.h"
#include "../../include/iocomponents/iochannel.h"
#include "../../include/iocomponents/cpuchannel.h"

IOBus* IOBus::pInstance = nullptr;

IOBus* IOBus::GetInstance()
{
    if (IOBus::pInstance == nullptr)
    {
        IOBus::pInstance = new IOBus();
    }

    return IOBus::pInstance;
}

IOBus::IOBus()
{
    this->ClearIRQLine();
    this->m_channelLut.fill(nullptr);
}

IOBus::~IOBus()
{
}

void IOBus::AttachIOChannel(IOChannel *pChannel)
{
    this->m_attachedIOChannels.push_back(std::shared_ptr<IOChannel>(pChannel));
    this->m_lutDirty = true;
}

void IOBus::DetachIOChannel(IOChannel *pChannel)
{
    for (std::size_t i = 0; i < this->m_attachedIOChannels.size(); ++i)
    {
        if (this->m_attachedIOChannels.at(i).get() == pChannel)
        {
            this->m_attachedIOChannels.erase(this->m_attachedIOChannels.begin() + i);
        }
    }
    this->m_lutDirty = true;
}

void IOBus::Write(word address, byte value)
{
    IOChannel* channel = this->GetIOChannel(address);
    if (channel != nullptr)
    {
        channel->Write(address, value);
    }
}

byte IOBus::Read(word address)
{
    IOChannel* channel = this->GetIOChannel(address);
    if (channel != nullptr)
    {
        return channel->Read(address);
    }

    // The expansion space (0x0400-0x9FFF) and the optional ROM sockets
    // (0xB000-0xDFFF) are unmapped. A real AIM-65 bus floats high, so reads
    // return 0xFF rather than aborting the CPU thread.
    return 0xFF;
}

IOChannel* IOBus::GetIOChannel(word address) const
{
    this->EnsureLut();
    return this->m_channelLut[address];
}

void IOBus::EnsureLut() const
{
    if (this->m_lutDirty)
    {
        this->RebuildLut();
    }
}

void IOBus::RebuildLut() const
{
    // 0xF08C - PRDOT0: start of the printer buffer printing subroutine in the
    // Monitor ROM (called from 0xFF4B). Both the ROM channel and the printer
    // channel claim it; the read is trapped to the printer so the buffer is
    // flushed instead of executing the ROM routine.
    const word PRDOT0_ADDR = 0xF08C;
    const word DRB_ADDR = 0xA800;

    this->m_channelLut.fill(nullptr);

    IOChannel* printerChannel = nullptr;
    for (const auto& channel : this->m_attachedIOChannels)
    {
        IOChannel* c = channel.get();
        for (word addr : c->GetAddressRange())
        {
            // First channel to claim an address wins, matching the former
            // linear scan which returned the first match.
            if (this->m_channelLut[addr] == nullptr)
            {
                this->m_channelLut[addr] = c;
            }
        }

        // The printer channel is the one recognising both the trapped
        // subroutine address and one of the printer registers.
        if (c->IsValidAddress(PRDOT0_ADDR) && c->IsValidAddress(DRB_ADDR))
        {
            printerChannel = c;
        }
    }

    if (printerChannel != nullptr)
    {
        this->m_channelLut[PRDOT0_ADDR] = printerChannel;
    }

    this->m_lutDirty = false;
}

void IOBus::SetIRQLine()
{
    m_irqLine = true;
}

void IOBus::ClearIRQLine()
{
    m_irqLine = false;
}

bool IOBus::IRQLine() const
{
    return m_irqLine;
}
