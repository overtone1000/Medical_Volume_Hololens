#include "pch.h"
#include "UserInputInterface.h"

UserInputInterface* UserInputInterface::current_input_recipient = nullptr;
std::mutex UserInputInterface::interaction_mutex;