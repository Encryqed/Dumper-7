#include "Unreal/Decryption.h"

DECRYPTION_HELPERS()

void Decryption::Init()
{
	/* Back4Blood (requires manual GNames override) */
	//DECRYPT_ObjectArray_ObjectsPtr([](const void* MemberAddress) -> uint8_t* { return reinterpret_cast<uint8_t*>(*reinterpret_cast<const uint64_t*>(MemberAddress) ^ 0x8375); })

	/* Multiversus [Unsupported, weird GObjects-struct] */
	//DECRYPT_ObjectArray_ObjectsPtr([](const void* MemberAddress) -> uint8_t* { return reinterpret_cast<uint8_t*>(*reinterpret_cast<const uint64_t*>(MemberAddress) ^ 0x1B5DEAFD6B4068C); })
}
