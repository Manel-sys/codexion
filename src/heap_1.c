/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_1.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 10:44:03 by manferre          #+#    #+#             */
/*   Updated: 2026/12/09 19:19:29 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	compare(t_scheduler scheduler, t_request *req1, t_request *req2)
{
	if (scheduler == FIFO)
	{
		if (req1->ticket < req2->ticket)
			return (1);
		return (0);
	}
	if (req1->deadline != req2->deadline)
		return (req1->deadline < req2->deadline);
	if (req1->coder->id % 2 != req2->coder->id % 2)
		return (req1->coder->id % 2 == 0);
	return (req1->ticket < req2->ticket);
}

static void	swap(t_pqueue *heap, int i, int j)
{
	t_request	tmp;

	tmp = heap->array[i];
	heap->array[i] = heap->array[j];
	heap->array[j] = tmp;
}

void	sift_up(t_pqueue *heap, int i)
{
	int	parent;

	if (heap == NULL || heap->array == NULL)
		return ;
	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (compare(heap->scheduler, &heap->array[i], &heap->array[parent]))
		{
			swap(heap, i, parent);
			i = parent;
		}
		else
			break ;
	}
}

void	sift_down(t_pqueue *heap, int i)
{
	int	l;
	int	r;
	int	best;

	if (heap == NULL || heap->array == NULL)
		return ;
	while (1)
	{
		l = 2 * i + 1;
		r = 2 * i + 2;
		best = i;
		if (l < heap->size)
			if (compare(heap->scheduler, &heap->array[l], &heap->array[best]))
				best = l;
		if (r < heap->size)
			if (compare(heap->scheduler, &heap->array[r], &heap->array[best]))
				best = r;
		if (best == i)
			break ;
		swap(heap, i, best);
		i = best;
	}
}

int	heap_push(t_pqueue *heap, t_request *req)
{
	if (heap == NULL || heap->array == NULL || heap->size == heap->capacity)
		return (1);
	heap->array[heap->size] = *req;
	heap->size++;
	sift_up(heap, heap->size - 1);
	return (0);
}
