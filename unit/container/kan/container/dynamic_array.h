#pragma once

#include <container_api.h>

#include <stdint.h>

#include <kan/api_common/c_header.h>
#include <kan/api_common/core_types.h>
#include <kan/api_common/highlight.h>
#include <kan/api_common/min_max.h>
#include <kan/memory_profiler/allocation_group.h>

/// \file
/// \brief Contains implementation of resizable array for trivially copyable and trivially movable items.
///
/// \par Definition
/// \parblock
/// Dynamic array is a wrapper on top of usual fixed size array that is able to change its capacity when requested.
/// \endparblock
///
/// \par Allocation policy
/// \parblock
/// All allocations are done using general allocator inside given allocation group.
/// \endparblock
///
/// \par Usage
/// \parblock
/// Dynamic array can be stored anywhere as `kan_dynamic_array_t` structure. Use `kan_dynamic_array_init` to initialize
/// array and claim resources and `kan_dynamic_array_shutdown` to release resources held by array. Keep in mind that
/// array knows nothing about item destruction, therefore it must be done manually before releasing resources.
///
/// Item management is fully described in documentation for appropriate functions that work with `kan_dynamic_array_t`.
///
/// Capacity is expected to be manually managed by user in order to make capacity management as efficient as possible.
/// It is better to let user decide what to do on overflow than just increase capacity by some modifier.
/// \endparblock
///
/// \par Thread safety
/// \parblock
/// This dynamic array implementation is not thread safe.
/// \endparblock

KAN_C_HEADER_BEGIN

/// \brief Contains all the data about dynamic array instance.
struct kan_dynamic_array_t
{
    kan_instance_size_t size;
    kan_instance_size_t capacity;
    uint8_t *data;

    kan_instance_size_t item_size;
    kan_instance_size_t item_alignment;
    kan_allocation_group_t allocation_group;
};

/// \brief Initializes given array instance for usage.
/// \param array Pointer to array instance.
/// \param initial_capacity Initial capacity of the array.
/// \param item_size Size of one item in bytes.
/// \param item_alignment Required alignment for items
/// \param allocation_group Allocation group to log memory usage.
CONTAINER_API void kan_dynamic_array_init (struct kan_dynamic_array_t *array,
                                           kan_instance_size_t initial_capacity,
                                           kan_instance_size_t item_size,
                                           kan_instance_size_t item_alignment,
                                           kan_allocation_group_t allocation_group);

/// \brief Initializes array instance by moving data into it from another instances.
/// \details Another instance will still be usable, but it will become empty.
CONTAINER_API void kan_dynamic_array_init_move (struct kan_dynamic_array_t *array,
                                                struct kan_dynamic_array_t *move_from_array);

/// \brief Attempts to increase array size, returns pointer to usable memory block for one item on success.
/// \details If array is already full, `NULL` will be returned instead of correct address.
CONTAINER_API void *kan_dynamic_array_add_last (struct kan_dynamic_array_t *array);

/// \brief Attempts to increase array size, returns pointer to memory block for one item at given index on success.
/// \details All the items after given index are moved using memory copying.
///          If array is already full, `NULL` will be returned instead of correct address.
CONTAINER_API void *kan_dynamic_array_add_at (struct kan_dynamic_array_t *array, kan_instance_size_t index);

/// \brief Removes item at given index. All the items after given index are moved using memory copying.
CONTAINER_API void kan_dynamic_array_remove_at (struct kan_dynamic_array_t *array, kan_instance_size_t index);

/// \brief Removes item at given index and copies last item to its place.
CONTAINER_API void kan_dynamic_array_remove_swap_at (struct kan_dynamic_array_t *array, kan_instance_size_t index);

/// \brief Sets new array capacity and moves all items to new data storage.
/// \invariant Capacity should not be zero.
CONTAINER_API void kan_dynamic_array_set_capacity (struct kan_dynamic_array_t *array, kan_instance_size_t new_capacity);

/// \brief Resets array size to zero.
/// \warning Keep in mind that array knows nothing about item destruction,
///          therefore it must be done manually before releasing resources.
CONTAINER_API void kan_dynamic_array_reset (struct kan_dynamic_array_t *array);

/// \brief Deinitializes array and releases all used resources.
/// \warning Keep in mind that array knows nothing about item destruction,
///          therefore it must be done manually before releasing resources.
CONTAINER_API void kan_dynamic_array_shutdown (struct kan_dynamic_array_t *array);

/// \brief Helper template for add-last-resize-if-full pattern.
/// \details "x" stands for size increase factor, "m" stands for minimum element count for capacity set.
///          For example, x2m1 means that if add last failed, then new capacity will be old capacity multiplied by 2,
///          but not less than 1 (zero multiplied by 2 is still zero).
///          This pattern was separated into inline helper due to being very common in cases that cannot precalculate
///          required capacity prior to adding all the elements.
static inline void *kan_dynamic_array_add_last_xxmm (struct kan_dynamic_array_t *array,
                                                     kan_instance_size_t x,
                                                     kan_instance_size_t m)
{
    void *spot = kan_dynamic_array_add_last (array);
    if (!spot)
    {
        kan_dynamic_array_set_capacity (array, KAN_MAX (m, array->size * x));
        spot = kan_dynamic_array_add_last (array);
    }

    return spot;
}

/// \brief `kan_dynamic_array_add_last_xxmm` shorthand for x2 multipliers.
static inline void *kan_dynamic_array_add_last_x2mm (struct kan_dynamic_array_t *array, kan_instance_size_t m)
{
    return kan_dynamic_array_add_last_xxmm (array, 2u, m);
}

/// \brief `kan_dynamic_array_add_last_xxmm` shorthand with x2 capacity increase and minimum of 1.
/// \details Useful for arrays that are expected to be very very small or for arrays of relatively big objects.
static inline void *kan_dynamic_array_add_last_x2m1 (struct kan_dynamic_array_t *array)
{
    return kan_dynamic_array_add_last_xxmm (array, 2u, 1u);
}

/// \brief `kan_dynamic_array_add_last_xxmm` shorthand with x2 capacity increase and minimum of 16.
/// \details Useful for arrays of small objects like pointers.
static inline void *kan_dynamic_array_add_last_x2m16 (struct kan_dynamic_array_t *array)
{
    return kan_dynamic_array_add_last_xxmm (array, 2u, 16u);
}

/// \def KAN_DYNAMIC_ARRAY_FOR_EACH
/// \brief Syntax sugar macro for a little bit more convenient for-each iteration on dynamic arrays.

#if defined(CMAKE_UNIT_FRAMEWORK_HIGHLIGHT)
#    define KAN_DYNAMIC_ARRAY_FOR_EACH(ARRAY, TYPE, NAME)                                                              \
        KAN_HIGHLIGHT_SIZEOF_POSSIBLE (TYPE);                                                                          \
        kan_memory_size_t NAME##_index = 0u;                                                                           \
        TYPE *NAME = NULL;                                                                                             \
        for (kan_memory_size_t fake_index_##NAME = 0u; fake_index_##NAME < 1u; ++fake_index_##NAME)
#else
#    define KAN_DYNAMIC_ARRAY_FOR_EACH(ARRAY, TYPE, NAME)                                                              \
        for (kan_memory_size_t NAME##_index = 0u; NAME##_index < (ARRAY).size; ++NAME##_index)                         \
        {                                                                                                              \
            TYPE *NAME = &((TYPE *) (ARRAY).data)[NAME##_index];                                                       \
            __CUSHION_WRAPPED__                                                                                        \
        }
#endif

/// \def KAN_DYNAMIC_ARRAY_SHUTDOWN_WITH_ITEMS
/// \brief Syntax sugar macro for a little bit more convenient destruction of dynamic arrays with per item destructors.

#if defined(CMAKE_UNIT_FRAMEWORK_HIGHLIGHT)
#    define KAN_DYNAMIC_ARRAY_SHUTDOWN_WITH_ITEMS(ARRAY, TYPE)                                                         \
        KAN_HIGHLIGHT_SIZEOF_POSSIBLE (TYPE);                                                                          \
        TYPE *value = NULL;                                                                                            \
        kan_dynamic_array_shutdown (&(ARRAY));
#else
#    define KAN_DYNAMIC_ARRAY_SHUTDOWN_WITH_ITEMS(ARRAY, TYPE)                                                         \
        KAN_DYNAMIC_ARRAY_FOR_EACH (ARRAY, TYPE, value) {__CUSHION_WRAPPED__} kan_dynamic_array_shutdown (&(ARRAY));
#endif

/// \def KAN_DYNAMIC_ARRAY_SHUTDOWN_WITH_ITEMS_AUTO
/// \brief Special version of KAN_DYNAMIC_ARRAY_SHUTDOWN_WITH_ITEMS for the case when
///        structs with default *_shutdown function are used.
/// \details Automatically calls shutdown on everything without requiring any code blocks from the user.

#if defined(CMAKE_UNIT_FRAMEWORK_HIGHLIGHT)
#    define KAN_DYNAMIC_ARRAY_SHUTDOWN_WITH_ITEMS_AUTO(ARRAY, TYPE_NAME_NO_SUFFIX)                                     \
        KAN_HIGHLIGHT_SIZEOF_POSSIBLE (struct TYPE_NAME_NO_SUFFIX##_t);                                                \
        kan_dynamic_array_shutdown (&(ARRAY));
#else
#    define KAN_DYNAMIC_ARRAY_SHUTDOWN_WITH_ITEMS_AUTO(ARRAY, TYPE_NAME_NO_SUFFIX)                                     \
        KAN_DYNAMIC_ARRAY_FOR_EACH (ARRAY, struct __CUSHION_EVALUATED_ARGUMENT__ (TYPE_NAME_NO_SUFFIX)##_t,            \
                                    array_item)                                                                        \
        {                                                                                                              \
            __CUSHION_EVALUATED_ARGUMENT__ (TYPE_NAME_NO_SUFFIX)##_shutdown (array_item);                              \
        }                                                                                                              \
        kan_dynamic_array_shutdown (&(ARRAY));
#endif

KAN_C_HEADER_END
