#pragma once
#include "../Observer/Notifier.h"
#include "ComputerLogicBuffer.h"
#include "ComputerLogicINTReg.h"
#include "ComputerLogicMemory.h"
#include "Word.h"
#include <array>
#include <cstddef>
#include <vector>


inline constexpr int MEMORY_SIZE = Word::MAX_ADDRESS + 1;
inline constexpr int PORT_COUNT = 4;

// sizes in bits
inline constexpr int DATA_REG_SIZE = Word::SIZE;
inline constexpr int ADDRESS_REG_SIZE = 15;
inline constexpr int FLAG_REG_SIZE = 1;
inline constexpr int PORT_VALUE_SIZE = 8;
inline constexpr int INT_REG_SIZE = 256;
inline constexpr int SW_REG_SIZE = 5;
inline constexpr int ICODE_REG_SIZE = 8;


// The values of everything except the memory
struct ComputerState
{
  static constexpr std::size_t BUFFER_COUNT = 29;

  std::array<Word, BUFFER_COUNT> buffers;
  std::vector<bool> interrupts;
};


class Computer
{
  Notifier m_Notifier;   // the observers of the whole machine

  // The list of all registers, flags, buses and ports is written only once.
  // A pointer to a member says which one, without saying of which computer.
  using BufferPointer = ComputerLogicBuffer Computer::*;
  static const std::array<BufferPointer, ComputerState::BUFFER_COUNT> buffers;

public:

  Computer() = default;
  Computer(const Computer&) = delete;
  Computer& operator=(const Computer&) = delete;

  // memory
  ComputerLogicMemory m_Memory{ m_Notifier, MEMORY_SIZE, "Memory" };

  // registers
  ComputerLogicBuffer m_RegA{ m_Notifier, ElementType::REGISTER, DATA_REG_SIZE, "Register A" };
  ComputerLogicBuffer m_RegMBR{ m_Notifier, ElementType::REGISTER, DATA_REG_SIZE, "Register MBR" };
  ComputerLogicBuffer m_RegPC{ m_Notifier, ElementType::REGISTER, ADDRESS_REG_SIZE, "Register PC" };
  ComputerLogicBuffer m_RegX{ m_Notifier, ElementType::REGISTER, ADDRESS_REG_SIZE, "Register X" };
  ComputerLogicBuffer m_RegMAR{ m_Notifier, ElementType::REGISTER, ADDRESS_REG_SIZE, "Register MAR" };
  ComputerLogicBuffer m_RegICODE{ m_Notifier, ElementType::REGISTER, ICODE_REG_SIZE, "Register ICODE" };
  ComputerLogicBuffer m_RegIR{ m_Notifier, ElementType::REGISTER, DATA_REG_SIZE, "Register IR" };
  ComputerLogicBuffer m_RegE{ m_Notifier, ElementType::REGISTER, FLAG_REG_SIZE, "Flag E" };
  ComputerLogicBuffer m_RegF{ m_Notifier, ElementType::REGISTER, FLAG_REG_SIZE, "Flag F" };
  ComputerLogicBuffer m_RegM{ m_Notifier, ElementType::REGISTER, FLAG_REG_SIZE, "Flag M" };
  ComputerLogicBuffer m_RegZ{ m_Notifier, ElementType::REGISTER, FLAG_REG_SIZE, "Flag Z" };
  ComputerLogicBuffer m_RegO{ m_Notifier, ElementType::REGISTER, FLAG_REG_SIZE, "Flag O" };
  ComputerLogicBuffer m_RegS{ m_Notifier, ElementType::REGISTER, FLAG_REG_SIZE, "Flag S" };
  ComputerLogicBuffer m_RegC{ m_Notifier, ElementType::REGISTER, FLAG_REG_SIZE, "Flag C" };
  ComputerLogicBuffer m_RegRES{ m_Notifier, ElementType::REGISTER, DATA_REG_SIZE, "Register RES" };
  ComputerLogicBuffer m_RegSW{ m_Notifier, ElementType::REGISTER, SW_REG_SIZE, "Register SW" };

  // INT register
  ComputerLogicINTReg m_RegINT{ m_Notifier, INT_REG_SIZE, "Register INT" };

  // Buses to memory
  ComputerLogicBuffer m_BusMEM_RW{ m_Notifier, ElementType::BUS, FLAG_REG_SIZE, "Memory Bus RW" };
  ComputerLogicBuffer m_BusMEM_Data{ m_Notifier, ElementType::BUS, DATA_REG_SIZE, "Memory Bus Data" };
  ComputerLogicBuffer m_BusMEM_Add{ m_Notifier, ElementType::BUS, ADDRESS_REG_SIZE, "Memory Bus Add" };

  // Buses to I/O
  ComputerLogicBuffer m_BusIO_RW{ m_Notifier, ElementType::BUS, FLAG_REG_SIZE, "IO Bus RW" };
  ComputerLogicBuffer m_BusIO_Data{ m_Notifier, ElementType::BUS, DATA_REG_SIZE, "IO Bus Data" };
  ComputerLogicBuffer m_BusIO_Add{ m_Notifier, ElementType::BUS, ADDRESS_REG_SIZE, "IO Bus Add" };

  // I/O ports
  ComputerLogicBuffer m_Port0{ m_Notifier, ElementType::PORT, PORT_VALUE_SIZE, "Port 0" };
  ComputerLogicBuffer m_Port1{ m_Notifier, ElementType::PORT, PORT_VALUE_SIZE, "Port 1" };
  ComputerLogicBuffer m_Port2{ m_Notifier, ElementType::PORT, PORT_VALUE_SIZE, "Port 2" };
  ComputerLogicBuffer m_Port3{ m_Notifier, ElementType::PORT, PORT_VALUE_SIZE, "Port 3" };

  // ALU registers
  ComputerLogicBuffer m_ALURegA{ m_Notifier, ElementType::REGISTER, DATA_REG_SIZE, "ALU Register A" };
  ComputerLogicBuffer m_ALURegMBR{ m_Notifier, ElementType::REGISTER, DATA_REG_SIZE, "ALU Register MBR" };
  ComputerLogicBuffer m_ALURegRes{ m_Notifier, ElementType::REGISTER, DATA_REG_SIZE, "ALU Register Result" };

  ComputerLogicBuffer& getPort(int number);   // a wrong number causes std::out_of_range

  // everything except the memory
  std::vector<const ComputerLogicElement*> getElements() const;

  // also a memory cell; null if there is no such name
  const ComputerLogicElement* findElement(const std::string &name) const;

  ComputerState getState() const;
  void setState(const ComputerState &state);

  void resetAll();

  Notifier& getNotifier() { return m_Notifier; }
};
