#include "alpch.h"
#include "Layer.h"

using namespace Almond;

Layer::Layer(std::string debugName)
	: m_DebugName(std::move(debugName))
{
}