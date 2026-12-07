/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_2.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 11:51:21 by manferre          #+#    #+#             */
/*   Updated: 2026/12/07 12:14:34 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	heap_init(t_pqueue *heap, int capacity, t_scheduler scheduler)
{
	if (heap == NULL)
		return (1);
	heap->array = malloc(sizeof(t_request) * capacity);
	if (heap->array == NULL)
		return (1);
	heap->size = 0;
	heap->capacity = capacity;
	heap->scheduler = scheduler;
	return (0);
}

void	heap_free(t_pqueue *heap)
{
	if (heap == NULL || heap->array == NULL)
		return ;
	free(heap->array);
	heap->array = NULL;
	heap->size = 0;
}

t_request	*heap_peek(t_pqueue *heap)
{
	if (heap == NULL || heap->array == NULL || heap->size == 0)
		return (NULL);
	return (&heap->array[0]);
}

int	heap_pop(t_pqueue *heap)
{
	if (heap == NULL || heap->array == NULL || heap->size == 0)
		return (1);
	heap->array[0] = heap->array[heap->size - 1];
	heap->size--;
	sift_down(heap, 0);
	return (0);
}
