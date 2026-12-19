#include <iostream>
#include <utility>

using namespace std;

static constexpr int InsertionThreshold = 26;

template<typename T, typename Compare>
T* median_three(T* a, T* b, T* c, Compare& comp)
{
	if (comp(*a, *b))
	{
		if (comp(*b, *c))
		{
			return b;
		}
		if (comp(*a, *c))
		{
			return c;
		}
		return a;
	}
	if (comp(*a, *c))
	{
		return a;
	}
	if (comp(*b, *c))
	{
		return c;
	}
	return b;
}

template<typename T>
void swap_move(T& a, T& b)
{
	if (&a == &b)
	{
		return;
	}
	T temp = move(a);
	a = move(b);
	b = move(temp);
}

template<typename T, typename Compare>
void insertion_sort(T* first, T* last, Compare& comp)
{
	if (last - first < 2)
	{
		return;
	}
	for (T* i = first + 1; i != last; ++i)
	{
		T value = move(*i);
		T* j = i;
		while (j != first && comp(value, *(j - 1)))
		{
			*j = move(*(j - 1));
			--j;
		}
		*j = move(value);
	}
}

template<typename T, typename Compare>
T* partition(T* first, T* last, Compare& comp)
{
	T* middle = first + (last - first) / 2;
	T* pPivot = median_three(first, middle, last - 1, comp);

	swap_move(*pPivot, *(last - 1));
	T pivot = move(*(last - 1));

	const int lastIndex = last - first - 1;

	int i = 0;
	int j = lastIndex - 1;
	while (i <= j)
	{
		while (i <= j && comp(first[i], pivot))
		{
			++i;
		}
		while (i <= j && comp(pivot, first[j]))
		{
			--j;
		}
		if (i < j)
		{
			swap_move(first[i], first[j]);
			++i;
			--j;
		}
		else
		{
			break;
		}
	}

	const int pivotIndex = i;
	if (pivotIndex == lastIndex)
	{
		first[lastIndex] = move(pivot);
	}
	else
	{
		swap_move(pivot, first[pivotIndex]);
		swap_move(pivot, first[lastIndex]);
	}
	return first + pivotIndex;
}

template<typename T, typename Compare>
void quicksort(T* first, T* last, Compare& comp)
{
	if (first == last)
	{
		return;
	}

	while (last - first > InsertionThreshold)
	{
		T* pivotPosition = partition(first, last, comp);

		T* leftFirst = first;
		T* leftLast = pivotPosition;
		T* rightFirst = pivotPosition + 1;
		T* rightLast = last;

		if (leftLast - leftFirst < rightLast - rightFirst)
		{
			quicksort(leftFirst, leftLast, comp);
			first = rightFirst;
		}
		else
		{
			quicksort(rightFirst, rightLast, comp);
			last = leftLast;
		}
	}

	insertion_sort(first, last, comp);
}