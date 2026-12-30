/*
 * Branchless.h
 *
 *  Created on: 16.08.2021
 *      Author: Max Zuidberg
 *
 *
 */

#ifndef BRANCHLESS_H_
#define BRANCHLESS_H_


#include <stdbool.h>
#include <stdint.h>


namespace Branchless {

/*
 * Like std::max and std::min but the arguments are values, not references.
 *
 * The TI compiler (v18.12, -O3) turns this into a comparison and a conditional
 * move, without a branch. The references of the std versions often force the
 * values onto the stack.
 *
 * CPU cycles, counted from the generated instructions:
 *              this   std::
 *   uint32_t:     3      11
 *   float:        6      15
 *
 * If one argument is NaN, the first one is returned. Hence the limit must come
 * first when limiting values that could be NaN.
 */
template<typename T>
inline T max(T a, T b)
{
    return (a < b) ? b : a;
}

template<typename T>
inline T min(T a, T b)
{
    return (b < a) ? b : a;
}

/*
 * There is no abs here because std::abs is always at least as fast: 1
 * instruction (VABS) for float, 3 for int32_t.
 */

template<typename T>
inline T sgn(T a)
{
    return (a >= 0) ? T(1) : T(-1);
}

};

#endif /* BRANCHLESS_H_ */
