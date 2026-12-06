
#include <cstdint>
#include "econ_item_attribute_manager.h"
#include "../../../sdk/interfaces/iresourcesystem.h"
#include "../../../sdk/entity.h"

/* This file is part of Nerv by remelt and flowars, licensed under the MIT license:
*
* MIT License
*
* Copyright(c) 2026 remelt and flowars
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

namespace {
	struct econ_item_attribute_t {
		char     pad_0000[0x30];
		uint16_t def_index;
		char     pad_0032[2];
		float    value;
		float    init_value;
		int32_t  refundable_currency;
		bool     set_bonus;
		char     pad_0041[7];
	};

	struct ptr_game_vector_t {
		uint64_t  size;
		uintptr_t ptr;
	};

	enum : uint16_t {
		ATTR_PAINT = 6,
		ATTR_PATTERN = 7,
		ATTR_WEAR = 8,
	};
}

namespace econ_item_attribute_manager {

	void create(C_EconItemView* item, int paint_kit, float wear, int seed) {
		if (!item || paint_kit <= 0)
			return;

		auto* attr_list = item->GetAttributeList();
		if (!attr_list)
			return;

		auto* vec = reinterpret_cast<ptr_game_vector_t*>(&attr_list->Attributes());
		if (vec->size != 0 || vec->ptr != 0)
			return;

		constexpr size_t attr_count = 3;
		auto* attrs = static_cast<econ_item_attribute_t*>(I::MemAlloc->Alloc(attr_count * sizeof(econ_item_attribute_t)));
		if (!attrs)
			return;

		memset(attrs, 0, attr_count * sizeof(econ_item_attribute_t));

		attrs[0].def_index = ATTR_PAINT;
		attrs[0].value = static_cast<float>(paint_kit);
		attrs[0].init_value = attrs[0].value;

		attrs[1].def_index = ATTR_PATTERN;
		attrs[1].value = static_cast<float>(seed >= 0 ? seed : 0);
		attrs[1].init_value = attrs[1].value;

		attrs[2].def_index = ATTR_WEAR;
		attrs[2].value = wear >= 0.0f ? wear : 0.01f;
		attrs[2].init_value = attrs[2].value;

		vec->size = attr_count;
		vec->ptr = reinterpret_cast<uintptr_t>(attrs);
	}

	void remove(C_EconItemView* item) {
		if (!item)
			return;

		auto* attr_list = item->GetAttributeList();
		if (!attr_list)
			return;

		auto* vec = reinterpret_cast<ptr_game_vector_t*>(&attr_list->Attributes());
		if (vec->size == 0)
			return;

		void* ptr = reinterpret_cast<void*>(vec->ptr);
		vec->size = 0;
		vec->ptr = 0;

		I::MemAlloc->Free(ptr);
	}
}
