#pragma once

#include "../common.h"

// used: fnv-1a hash
#include "../utilities/fnv1a.h"

#include <unordered_map>

/* This file is part of Asphyxia by maecry, licensed under the MIT license:
*
* MIT License
*
* Copyright(c) 2023 maecry
*
* Permission is hereby granted, free of charge, to any person obtaining a copy
* of this software and associated documentation files(the "Software"), to deal
* in the Software without restriction, including without limitation the rights
* to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
* copies of the Software, and to permit persons to whom the Software is
* furnished to do so, subject to the following conditions:
*
* The above copyright notice and this permission notice shall be included in all
* copies or substantial portions of the Software.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
* SOFTWARE.
*/

class ISchemaSystem;
struct SchemaClassInfoData_t;
struct CSchemaClassField;
struct CSchemaDeclaredClass;
struct CSchemaDeclaredClassEntry;
struct CSchemaTypeScope;

#define SCHEMA_ADD_OFFSET(TYPE, NAME, OFFSET)                                                                  \
	[[nodiscard]] __forceinline std::add_lvalue_reference_t<TYPE> NAME()                                       \
	{                                                                                                          \
		static const std::uint32_t uOffset = OFFSET;                                                           \
		return *reinterpret_cast<std::add_pointer_t<TYPE>>(reinterpret_cast<std::uint8_t*>(this) + (uOffset)); \
	}

#define SCHEMA_ADD_POFFSET(TYPE, NAME, OFFSET)                                                                \
	[[nodiscard]] __forceinline std::add_pointer_t<TYPE> NAME()                                               \
	{                                                                                                         \
		const static std::uint32_t uOffset = OFFSET;                                                          \
		return reinterpret_cast<std::add_pointer_t<TYPE>>(reinterpret_cast<std::uint8_t*>(this) + (uOffset)); \
	}
#define SCHEMA_ADD_ARRAY_OFFSET(TYPE, NAME, FIELD, ADDITIONAL)                                                \
	[[nodiscard]] __forceinline std::add_pointer_t<TYPE> NAME()                                               \
	{                                                                                                         \
		static const std::uint32_t uOffset = SCHEMA::GetOffset(FNV1A::HashConst(FIELD)) + ADDITIONAL;         \
		return reinterpret_cast<std::add_pointer_t<TYPE>>(reinterpret_cast<std::uint8_t*>(this) + (uOffset)); \
	}

#define SCHEMA_ADD_FIELD_OFFSET(TYPE, NAME, FIELD, ADDITIONAL) SCHEMA_ADD_OFFSET(TYPE, NAME, SCHEMA::GetOffset(FNV1A::HashConst(FIELD)) + ADDITIONAL)
#define SCHEMA_ADD_FIELD(TYPE, NAME, FIELD) SCHEMA_ADD_FIELD_OFFSET(TYPE, NAME, FIELD, 0U)
#define SCHEMA_ADD_PFIELD_OFFSET(TYPE, NAME, FIELD, ADDITIONAL) SCHEMA_ADD_POFFSET(TYPE, NAME, SCHEMA::GetOffset(FNV1A::HashConst(FIELD)) + ADDITIONAL)
#define SCHEMA_ADD_PFIELD(TYPE, NAME, FIELD) SCHEMA_ADD_PFIELD_OFFSET(TYPE, NAME, FIELD, 0U)
#define SCHEMA_ADD_ARRAY(TYPE, NAME, FIELD) SCHEMA_ADD_ARRAY_OFFSET(TYPE, NAME, FIELD, 0U)


namespace SCHEMA
{
	//inline std::unordered_map<std::string, uint32_t> m_fieldCache;

	bool Setup();

	//uint32_t Get(const char*, const char*, const char*);

	[[nodiscard]] std::uint32_t GetOffset(const FNV1A_t uHashedFieldName);

	//bool FindDeclaredClass(CSchemaTypeScope*, const char*, CSchemaDeclaredClass**);
}
