#pragma once

#include <map>
#include <string>
#include <cstdint>

namespace Decryption
{
	// Pointer decryptors: take address of the member (where the pointer is stored); read + decrypt inside, return decrypted address.
	inline uint8_t* (*FFieldClass_SuperClass)(const void* MemberAddress)                = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*FField_Owner)(const void* MemberAddress)                          = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*FField_Class)(const void* MemberAddress)                          = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*FField_Next)(const void* MemberAddress)                           = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*FField_EditorOnlyMetadata)(const void* MemberAddress)             = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UObject_Vft)(const void* MemberAddress)                           = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UObject_Class)(const void* MemberAddress)                         = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UObject_Outer)(const void* MemberAddress)                         = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UField_Next)(const void* MemberAddress)                           = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UStruct_SuperStruct)(const void* MemberAddress)                   = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UStruct_Children)(const void* MemberAddress)                      = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UStruct_ChildProperties)(const void* MemberAddress)               = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UClass_ClassDefaultObject)(const void* MemberAddress)             = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*UFunction_ExecFunction)(const void* MemberAddress)                = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*ByteProperty_Enum)(const void* MemberAddress)                     = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*ObjectProperty_PropertyClass)(const void* MemberAddress)          = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*ClassProperty_MetaClass)(const void* MemberAddress)               = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*StructProperty_Struct)(const void* MemberAddress)                 = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*ArrayProperty_Inner)(const void* MemberAddress)                   = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*DelegateProperty_SignatureFunction)(const void* MemberAddress)    = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*MapProperty_KeyProperty)(const void* MemberAddress)               = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*MapProperty_ValueProperty)(const void* MemberAddress)             = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*SetProperty_ElementProp)(const void* MemberAddress)               = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*EnumProperty_UnderlayingProperty)(const void* MemberAddress)      = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*EnumProperty_Enum)(const void* MemberAddress)                     = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*FieldPathProperty_FieldClass)(const void* MemberAddress)          = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*OptionalProperty_ValueProperty)(const void* MemberAddress)        = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*ObjectArray_ObjectsPtr)(const void* MemberAddress)                = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*ObjectArray_ChunkPtr)(const void* MemberAddress)                  = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*ObjectArray_FUObjectItem_Object)(const void* MemberAddress)       = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };
	inline uint8_t* (*GWorld)(const void* MemberAddress)                                = [](const void* MemberAddress) -> uint8_t* { return static_cast<uint8_t*>(*reinterpret_cast<void* const*>(MemberAddress)); };

	// Value decryptors (encrypted -> decrypted value)
	inline int32_t  (*UObject_Flags)(const void* Address)             = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int32_t  (*UObject_Index)(const void* Address)             = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int32_t  (*FName_CompIdx)(const void* Address)             = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int32_t  (*FName_Number)(const void* Address)              = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline uint64_t (*FFieldClass_Id)(const void* Address)            = [](const void* Address) -> uint64_t { return *reinterpret_cast<const uint64_t*>(Address); };
	inline uint64_t (*FFieldClass_CastFlags)(const void* Address)     = [](const void* Address) -> uint64_t { return *reinterpret_cast<const uint64_t*>(Address); };
	inline uint32_t (*FFieldClass_ClassFlags)(const void* Address)    = [](const void* Address) -> uint32_t { return *reinterpret_cast<const uint32_t*>(Address); };
	inline uint8_t  (*UEnum_UnderlyingType)(const void* Address)      = [](const void* Address) -> uint8_t  { return *reinterpret_cast<const uint8_t*>(Address); };
	inline int32_t  (*UStruct_Size)(const void* Address)              = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int16_t  (*UStruct_MinAlignment)(const void* Address)      = [](const void* Address) -> int16_t  { return *reinterpret_cast<const int16_t*>(Address); };
	inline uint64_t (*UClass_CastFlags)(const void* Address)          = [](const void* Address) -> uint64_t { return *reinterpret_cast<const uint64_t*>(Address); };
	inline uint32_t (*UFunction_FunctionFlags)(const void* Address)   = [](const void* Address) -> uint32_t { return *reinterpret_cast<const uint32_t*>(Address); };
	inline int32_t  (*Property_ArrayDim)(const void* Address)         = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int32_t  (*Property_ElementSize)(const void* Address)      = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int32_t  (*Property_Offset_Internal)(const void* Address)  = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline uint64_t (*Property_PropertyFlags)(const void* Address)    = [](const void* Address) -> uint64_t { return *reinterpret_cast<const uint64_t*>(Address); };
	inline int32_t  (*ObjectArray_NumElements)(const void* Address)   = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int32_t  (*ObjectArray_MaxElements)(const void* Address)   = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int32_t  (*ObjectArray_NumChunks)(const void* Address)     = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };
	inline int32_t  (*ObjectArray_MaxChunks)(const void* Address)     = [](const void* Address) -> int32_t  { return *reinterpret_cast<const int32_t*>(Address); };

	inline std::map<std::string, std::string> LambdaStrs;
	extern const char* const HelpersStr;

	void Init();
}

/*
 * Example pointer
 *   DECRYPT_UObject_Class([](const void* MemberAddress) -> uint8_t* {
 *       const uintptr_t Stored = *reinterpret_cast<const uintptr_t*>(MemberAddress);
 *       const uintptr_t Key = 0xDEADBEEFULL;
 *       void* const DecryptedPtr = reinterpret_cast<void*>(Stored ^ Key);
 *       return static_cast<uint8_t*>(DecryptedPtr);
 *   })
 *
 * Example value (with key 4 bytes after the member):
 *   DECRYPT_FName_CompIdx([](const void* Address) -> int32_t {
 *       const int32_t Raw = *reinterpret_cast<const int32_t*>(Address);
 *       const int32_t Key = *reinterpret_cast<const int32_t*>(static_cast<const uint8_t*>(Address) + 0x4);
 *       return Raw ^ Key;
 *   })
 *
 * Example helper function (shared by multiple members, must be inline):
 *   DECRYPTION_HELPERS(
 *       inline int32_t DecryptInt(const void* Address, uint32_t Key) { return *reinterpret_cast<const int32_t*>(Address) ^ Key; }
 *   )
 *
 * Everything set here is also emitted into the SDK, make sure only to use types and functions which exist in the SDK.
 * Decryptors can't call each other in the SDK, put shared code into DECRYPTION_HELPERS instead.
 */
#define DECRYPTION_TO_STRING(...) "" #__VA_ARGS__
#define DECRYPTION_HELPERS(...) __VA_ARGS__ const char* const Decryption::HelpersStr = DECRYPTION_TO_STRING(__VA_ARGS__);

#define DECRYPT_MEMBER(Member, ...) (Decryption::Member = (__VA_ARGS__), Decryption::LambdaStrs[#Member] = #__VA_ARGS__);

#define DECRYPT_FFieldClass_SuperClass(...)              DECRYPT_MEMBER(FFieldClass_SuperClass, __VA_ARGS__)
#define DECRYPT_FField_Owner(...)                        DECRYPT_MEMBER(FField_Owner, __VA_ARGS__)
#define DECRYPT_FField_Class(...)                        DECRYPT_MEMBER(FField_Class, __VA_ARGS__)
#define DECRYPT_FField_Next(...)                         DECRYPT_MEMBER(FField_Next, __VA_ARGS__)
#define DECRYPT_FField_EditorOnlyMetadata(...)           DECRYPT_MEMBER(FField_EditorOnlyMetadata, __VA_ARGS__)
#define DECRYPT_UObject_Vft(...)                         DECRYPT_MEMBER(UObject_Vft, __VA_ARGS__)
#define DECRYPT_UObject_Class(...)                       DECRYPT_MEMBER(UObject_Class, __VA_ARGS__)
#define DECRYPT_UObject_Outer(...)                       DECRYPT_MEMBER(UObject_Outer, __VA_ARGS__)
#define DECRYPT_UField_Next(...)                         DECRYPT_MEMBER(UField_Next, __VA_ARGS__)
#define DECRYPT_UStruct_SuperStruct(...)                 DECRYPT_MEMBER(UStruct_SuperStruct, __VA_ARGS__)
#define DECRYPT_UStruct_Children(...)                    DECRYPT_MEMBER(UStruct_Children, __VA_ARGS__)
#define DECRYPT_UStruct_ChildProperties(...)             DECRYPT_MEMBER(UStruct_ChildProperties, __VA_ARGS__)
#define DECRYPT_UClass_ClassDefaultObject(...)           DECRYPT_MEMBER(UClass_ClassDefaultObject, __VA_ARGS__)
#define DECRYPT_UFunction_ExecFunction(...)              DECRYPT_MEMBER(UFunction_ExecFunction, __VA_ARGS__)
#define DECRYPT_ByteProperty_Enum(...)                   DECRYPT_MEMBER(ByteProperty_Enum, __VA_ARGS__)
#define DECRYPT_ObjectProperty_PropertyClass(...)        DECRYPT_MEMBER(ObjectProperty_PropertyClass, __VA_ARGS__)
#define DECRYPT_ClassProperty_MetaClass(...)             DECRYPT_MEMBER(ClassProperty_MetaClass, __VA_ARGS__)
#define DECRYPT_StructProperty_Struct(...)               DECRYPT_MEMBER(StructProperty_Struct, __VA_ARGS__)
#define DECRYPT_ArrayProperty_Inner(...)                 DECRYPT_MEMBER(ArrayProperty_Inner, __VA_ARGS__)
#define DECRYPT_DelegateProperty_SignatureFunction(...)  DECRYPT_MEMBER(DelegateProperty_SignatureFunction, __VA_ARGS__)
#define DECRYPT_MapProperty_KeyProperty(...)             DECRYPT_MEMBER(MapProperty_KeyProperty, __VA_ARGS__)
#define DECRYPT_MapProperty_ValueProperty(...)           DECRYPT_MEMBER(MapProperty_ValueProperty, __VA_ARGS__)
#define DECRYPT_SetProperty_ElementProp(...)             DECRYPT_MEMBER(SetProperty_ElementProp, __VA_ARGS__)
#define DECRYPT_EnumProperty_UnderlayingProperty(...)    DECRYPT_MEMBER(EnumProperty_UnderlayingProperty, __VA_ARGS__)
#define DECRYPT_EnumProperty_Enum(...)                   DECRYPT_MEMBER(EnumProperty_Enum, __VA_ARGS__)
#define DECRYPT_FieldPathProperty_FieldClass(...)        DECRYPT_MEMBER(FieldPathProperty_FieldClass, __VA_ARGS__)
#define DECRYPT_OptionalProperty_ValueProperty(...)      DECRYPT_MEMBER(OptionalProperty_ValueProperty, __VA_ARGS__)
#define DECRYPT_ObjectArray_ObjectsPtr(...)              DECRYPT_MEMBER(ObjectArray_ObjectsPtr, __VA_ARGS__)
#define DECRYPT_ObjectArray_ChunkPtr(...)                DECRYPT_MEMBER(ObjectArray_ChunkPtr, __VA_ARGS__)
#define DECRYPT_ObjectArray_FUObjectItem_Object(...)     DECRYPT_MEMBER(ObjectArray_FUObjectItem_Object, __VA_ARGS__)
#define DECRYPT_ObjectArray_NumElements(...)             DECRYPT_MEMBER(ObjectArray_NumElements, __VA_ARGS__)
#define DECRYPT_ObjectArray_MaxElements(...)             DECRYPT_MEMBER(ObjectArray_MaxElements, __VA_ARGS__)
#define DECRYPT_ObjectArray_NumChunks(...)               DECRYPT_MEMBER(ObjectArray_NumChunks, __VA_ARGS__)
#define DECRYPT_ObjectArray_MaxChunks(...)               DECRYPT_MEMBER(ObjectArray_MaxChunks, __VA_ARGS__)
#define DECRYPT_GWorld(...)                              DECRYPT_MEMBER(GWorld, __VA_ARGS__)
#define DECRYPT_UObject_Flags(...)                       DECRYPT_MEMBER(UObject_Flags, __VA_ARGS__)
#define DECRYPT_UObject_Index(...)                       DECRYPT_MEMBER(UObject_Index, __VA_ARGS__)
#define DECRYPT_FFieldClass_Id(...)                      DECRYPT_MEMBER(FFieldClass_Id, __VA_ARGS__)
#define DECRYPT_FFieldClass_CastFlags(...)               DECRYPT_MEMBER(FFieldClass_CastFlags, __VA_ARGS__)
#define DECRYPT_FFieldClass_ClassFlags(...)              DECRYPT_MEMBER(FFieldClass_ClassFlags, __VA_ARGS__)
#define DECRYPT_UEnum_UnderlyingType(...)                DECRYPT_MEMBER(UEnum_UnderlyingType, __VA_ARGS__)
#define DECRYPT_UStruct_Size(...)                        DECRYPT_MEMBER(UStruct_Size, __VA_ARGS__)
#define DECRYPT_UStruct_MinAlignment(...)                DECRYPT_MEMBER(UStruct_MinAlignment, __VA_ARGS__)
#define DECRYPT_UClass_CastFlags(...)                    DECRYPT_MEMBER(UClass_CastFlags, __VA_ARGS__)
#define DECRYPT_UFunction_FunctionFlags(...)             DECRYPT_MEMBER(UFunction_FunctionFlags, __VA_ARGS__)
#define DECRYPT_Property_ArrayDim(...)                   DECRYPT_MEMBER(Property_ArrayDim, __VA_ARGS__)
#define DECRYPT_Property_ElementSize(...)                DECRYPT_MEMBER(Property_ElementSize, __VA_ARGS__)
#define DECRYPT_Property_Offset_Internal(...)            DECRYPT_MEMBER(Property_Offset_Internal, __VA_ARGS__)
#define DECRYPT_Property_PropertyFlags(...)              DECRYPT_MEMBER(Property_PropertyFlags, __VA_ARGS__)
#define DECRYPT_FName_CompIdx(...)                       DECRYPT_MEMBER(FName_CompIdx, __VA_ARGS__)
#define DECRYPT_FName_Number(...)                        DECRYPT_MEMBER(FName_Number, __VA_ARGS__)
