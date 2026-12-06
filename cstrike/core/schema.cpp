#include "schema.h"

// used: [stl] vector
#include <vector>
// used: [stl] find_if
#include <algorithm>

// used: getworkingpath
#include "../core.h"

// used: ischemasystem
#include "interfaces.h"
#include "../sdk/interfaces/ischemasystem.h"

// used: l_print
#include "../utilities/log.h"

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

struct SchemaData_t
{
	FNV1A_t uHashedFieldName = 0x0ULL;
	std::uint32_t uOffset = 0x0U;
};

static std::vector<SchemaData_t> vecSchemaData;

bool SCHEMA::Setup()
{
	CSchemaSystemTypeScope* pClientTypeScope = I::SchemaSystem->FindTypeScopeForModule(CS_XOR("client.dll"));
	if (!pClientTypeScope)
		return false;

	for (uint16_t c = 0; c < pClientTypeScope->declared_classes_num; ++c)
	{
		declared_class_entry& entry = pClientTypeScope->declared_classes[c];
		declared_class* pDeclaredClassInfo = entry.declared_classes;

		if (!pDeclaredClassInfo || !pDeclaredClassInfo->schema_class)
			continue;

		const char* class_name = pDeclaredClassInfo->schema_class->name;
		if (!class_name)
			continue;

		schema_field* fields = pDeclaredClassInfo->schema_class->fields;
		uint16_t fields_count = pDeclaredClassInfo->schema_class->fields_num;

		if (!fields)
			continue;

		for (uint16_t f = 0; f < fields_count; ++f)
		{
			const char* field_name = fields[f].name;
			if (!field_name)
				continue;

			CRT::String_t<MAX_PATH> szFieldClassBuffer(CS_XOR("%s->%s"), class_name, field_name);
			vecSchemaData.emplace_back(FNV1A::Hash(szFieldClassBuffer.Data()), fields[f].offset);
		}
	}

	return true;
}

std::uint32_t SCHEMA::GetOffset(const FNV1A_t uHashedFieldName)
{
	if (const auto it = std::ranges::find_if(vecSchemaData, [uHashedFieldName](const SchemaData_t& data)
		{ return data.uHashedFieldName == uHashedFieldName; });
	it != vecSchemaData.end())
		return it->uOffset;

	L_PRINT(LOG_ERROR) << CS_XOR("failed to find offset for field with hash: ") << L::AddFlags(LOG_MODE_INT_FORMAT_HEX | LOG_MODE_INT_SHOWBASE) << uHashedFieldName;

	CS_ASSERT(false); // schema field not found
	return 0U;
}
