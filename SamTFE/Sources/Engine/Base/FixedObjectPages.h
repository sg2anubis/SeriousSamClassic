/* Copyright (c) 2002-2012 Croteam Ltd.
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

#ifndef SE_INCL_FIXEDOBJECTPAGES_H
#define SE_INCL_FIXEDOBJECTPAGES_H

#include <Engine/Base/Lists.h>
#include <Engine/Base/Synchronization.h>
#include <malloc.h>
#include <new>

/*
 * Stable slots for small objects with irregular lifetimes. A page can
 * be returned as soon as its last live object is destroyed.
 */
template<class Type>
class CFixedObjectPages {
  static constexpr size_t PageBytes = 4096;

  struct FreeSlot {
    FreeSlot *next;
  };

  struct Page {
    CListNode available;
    FreeSlot *free;
    size_t used;
  };

  struct Slot {
    alignas(Type) unsigned char bytes[sizeof(Type)];
  };

  static constexpr size_t SlotCount = (PageBytes - sizeof(Page)) / sizeof(Slot);
  static_assert(SlotCount > 0 && sizeof(Page) % alignof(Slot) == 0,
                "The page must contain aligned object slots");
  static_assert(sizeof(FreeSlot) <= sizeof(Slot) && alignof(FreeSlot) <= alignof(Slot),
                "An unused object slot holds a free-list link");

  CListHead availablePages;
  CTCriticalSection lock;

  Page *AllocatePage()
  {
    void *memory = memalign(PageBytes, PageBytes);
    if (!memory) throw std::bad_alloc();
    auto *page = ::new (memory) Page{};
    auto *storage = static_cast<unsigned char *>(memory) + sizeof(Page);
    for (size_t i = SlotCount; i > 0; --i) {
      auto *slot = storage + (i - 1) * sizeof(Slot);
      page->free = ::new (slot) FreeSlot{page->free};
    }
    availablePages.AddHead(page->available);
    return page;
  }

public:
  void *Allocate()
  {
    CTSingleLock hold(&lock, TRUE);
    Page *page = availablePages.IsEmpty()
        ? AllocatePage()
        : reinterpret_cast<Page *>(&availablePages.Head());
    FreeSlot *slot = page->free;
    page->free = slot->next;
    ++page->used;
    if (!page->free) page->available.Remove();
    return slot;
  }

  void Free(void *pointer) noexcept
  {
    if (!pointer) return;
    CTSingleLock hold(&lock, TRUE);
    const auto address = reinterpret_cast<uintptr_t>(pointer);
    auto *page = reinterpret_cast<Page *>(address & ~uintptr_t(PageBytes - 1));
    if (!page->free) availablePages.AddHead(page->available);
    page->free = ::new (pointer) FreeSlot{page->free};
    if (--page->used == 0) {
      page->available.Remove();
      page->~Page();
      free(page);
    }
  }

  CFixedObjectPages() = default;
  CFixedObjectPages(const CFixedObjectPages &) = delete;
  CFixedObjectPages &operator=(const CFixedObjectPages &) = delete;
};

#endif
