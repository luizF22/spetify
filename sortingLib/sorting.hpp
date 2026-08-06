/*!
 * Insertion and Merge sorting algorithms that work on a data range.
 * @author Luis Filipe de Sousa, Edvaldo Henrique dos Santos
 * @date June 9th, 2026.
 * @file sorting.h
 */

#ifndef SORTING_H
#define SORTING_H

#include <cstddef>
#include <sstream>
#include <utility>
using std::ostringstream;
#include <iterator>
using std::next;
using std::ostream_iterator;
#include <functional>
using std::function;
using std::less;
#include <vector>
using std::vector;
#include <array>
using std::array;
#include <algorithm>
using std::copy;
using std::for_each;
using std::max_element;
#include <cmath>
using std::pow;
#include <string>
using std::string;
using std::to_string;

namespace sa
{ // sa = sorting algorithms
/// Prints out the range to a string and returns it to the client.
template <typename FwrdIt> std::string to_string(FwrdIt first, FwrdIt last)
{
  std::ostringstream oss;
  oss << "[ ";
  while (first != last)
  {
    oss << *first++ << " ";
  }
  oss << "]";
  return oss.str();
}

//{{{ INSERTION SORT
/// Implementation of the Insertion Sort algorithm.
template <typename DataType, typename Compare>
void insertion_sort(DataType *first, DataType *last, Compare cmp)
{
  if (first == last)
    return;

  DataType *i = first + 1;
  while (i < last)
  {
    DataType *j = i;

    while (j > first && cmp(*j, *(j - 1)))
    {
      std::swap(*j, *(j - 1));
      --j;
    }

    ++i;
  }
}
//}}} INSERTION SORT

//{{{ MERGE SORT

template <typename DataType, typename Compare>
void merge_array(DataType *first, DataType *mid, DataType *last, Compare cmp)
{
  size_t leftSize = std::distance(first, mid);
  size_t rightSize = std::distance(mid, last);

  DataType *left = new DataType[leftSize];
  DataType *right = new DataType[rightSize];
  std::copy(first, mid, left);
  std::copy(mid, last, right);

  auto lStart = left;
  auto lEnd = left + leftSize;
  auto rStart = right;
  auto rEnd = right + rightSize;

  while (first != last)
  {
    if (lStart == lEnd)
    {
      std::copy(rStart, rEnd, first);
      break;
    }
    if (rStart == rEnd)
    {
      std::copy(lStart, lEnd, first);
      break;
    }
    if (cmp(*lStart, *rStart))
    {
      *first = *lStart;
      ++lStart;
    }
    else
    {
      *first = *rStart;
      ++rStart;
    }
    ++first;
  }

  delete[] left;
  delete[] right;
}

template <typename DataType, typename Compare>
void merge(DataType *first, DataType *last, Compare cmp)
{
  if (last - first <= 1)
  {
    return;
  }

  DataType *mid = first + (last - first) / 2;

  merge(first, mid, cmp);
  merge(mid, last, cmp);

  merge_array(first, mid, last, cmp);
}
//}}} MERGE SORT

//{{{ SELECTION SORT

// =============================================================================
// [MISSÃO 2.3 - INÍCIO: Ordenação por Seleção (Selection Sort)]
// =============================================================================

/// Implementation of the Selection Sort algorithm.
template <typename DataType, typename Compare>
void selection_sort(DataType *first, DataType *last, Compare cmp)
{
  //msm q com 0 elementos já esteja ordenado, precisa sim de tratamento pq vai entrar no for
  //com 1 elemento, ok, i == last - 1, loop nem roda, mas com 0
  //first == last, então last - 1 é um ponteiro antes do inicio do array, q já n tá definido aqui
  //a condição ainda seria i != last - 1 => first != first - 1 q é verdadeiro, e aí o loop ia tentar pegar memoria de fora do array
  if (first == last) { return; } //custa nada ter isso igual o merge e insertion né


  //fiz sorts separados ent vou literalmente só sair copiando oq fiz e ir trocnaod os nomes
  //invés de usar só "i", aqui é um ponteiro que apont p fora do array, first a last é esse intervalo
  for (DataType *i = first; i != last - 1; ++i) {
      //min it so p guardar o ponteiro promenor elemento visto até agr e o j vai varrer td, comparando
      DataType *min_it = i;
      for (DataType *j = i + 1; j != last; ++j) {
        //aqui é a maior diff
        //*j desreferncia o ponteiro (e o cmp seria a substituiçao do < no meu (qqsue o msm q fizeram no insertion)) 
        //e se alguém passar um ngc tipo greater<int> como cmp, essa msm func ordena decrescente sem mudar nd
        if (cmp(*j, *min_it)) {min_it = j;}
      }
      std::swap(*i, *min_it);
      //ingual a um swap normal, só q ao inves de trocar indices eu troco o conteudo q tão apontando
  }
}

// =============================================================================
// [MISSÃO 2.3 - FIM]
// =============================================================================

//}}} SELECTION SORT

//{{{ QUICK SORT

// =============================================================================
// [MISSÃO 5.1 - INÍCIO: Ordenação Rápida (Quick Sort) -- revisão do Dia 2]
// =============================================================================

template <typename DataType, typename Compare> void quick_sort(DataType *first, DataType *last, Compare cmp)
{
    //igual no merge, se o uintervalo itver 0 ou 1, já tá ordenads
    if (last - first <= 1) { return; }
//q enfuricemento em meu coraçao por escerver em ingles
    //a ideia do quick em ação, escolhe pivo, reorganiza array, esquerda menor, direita maior... o basico
    DataType *pivot = last - 1;
    DataType *i = first;
    //j percorre td o intervalo (tiranod pivo), i marca o limite, tudo antes foi trocado pralá
    for (DataType *j = first; j != pivot; ++j) {
      //td vez q cmp é verdade, troca esse elemnto pra dentro da região menor (o i) e aí avança i dnv
      //se n, j avança e i fica parado
      if (cmp(*j, *pivot)) {
        std::swap(*i, *j);
        //TODO
        ++i;
      }
    }
    std::swap(*i, *pivot);//dps do loop, i aponta pra 1° posição da região maior, é lá ond o pivo deve ficar. troca o pivo pra essa pos
    //i é um contador q só fecha no fim do loop, o swap dop ivo depende desse valor final (outra forma de falar pq fazer dps do for)
    quick_sort(first, i, cmp);
    quick_sort(i + 1, last, cmp);
    //dps da troca, i é a pos final do pivo
    //chama recursivamente pra esquerda (first até i, sem pivo) e pra direita (i + 1 até last, sem pivo DNV)
  }


// =============================================================================
// [MISSÃO 5.1 - FIM]
// =============================================================================

//}}} QUICK SORT

}; // namespace sa
#endif // SORTING_H
