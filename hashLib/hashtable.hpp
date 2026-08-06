/*!
 * Simple hash table with separate chaining (array of buckets, each a
 * linked list). Not used by the project itself -- this is a standalone
 * exercise to build the mechanism std::unordered_map hides from you.
 * @file hashtable.hpp
 */

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <functional>
#include <list>
#include <utility>
#include <vector>

namespace ht // ht = hash table
{

template <typename Key, typename Value> class HashTable
{
private:
  static const size_t BUCKET_COUNT = 16;
  std::vector<std::list<std::pair<Key, Value>>> m_buckets;

  size_t bucket_index(const Key &key) const
  {
    return std::hash<Key>{}(key) % BUCKET_COUNT;
  }

public:
  HashTable() : m_buckets(BUCKET_COUNT) {}

  // =============================================================================
  // [MISSÃO 4.1 - INÍCIO: Inserção com encadeamento separado (Separate Chaining)]
  // =============================================================================

  // Insere o par (key, value) na tabela. Se 'key' já existir, atualiza o
  // valor em vez de duplicar a entrada.
  void insert(const Key &key, const Value &value)
  {
    auto &bucket = m_buckets[bucket_index(key)];
    //msm logica do find, tem q localizar qual dos 16 boquts é o dono dessa chave
    //bucket é ref inclusive, n copia, se alterar aqui altera a lista m_buckets
    for (auto &entry : bucket) {//passa por ref já q QUEREMOS q ela mude (actually, sem isso a mudança n afetaria o loop principal)
      //vai ter literal (quae) msm estrutura do find, percorre a lista comparando com a entry com key
      //diff é oq fazer se cair no if, e ao invés de retornar, a gente sobescreve. "se a chave já existir, att e n duplica o valor"
      if (entry.first == key) {
        entry.second = value;
        return;//corta a func só dale
      }
    }    
    bucket.push_back({key, value}); //se sair do for sem achar nada, roda isso q cria um pair<key, value> novo e joga no fim do bucket

  }

  // =============================================================================
  // [MISSÃO 4.1 - FIM]
  // =============================================================================

  // Procura 'key' na tabela. Devolve um ponteiro pro valor correspondente
  // se encontrar, ou nullptr se não encontrar. Já implementada -- útil pra
  // testar sua insert() acima.
  Value *find(const Key &key)
  {
    auto &bucket = m_buckets[bucket_index(key)];

    for (auto &entry : bucket)
      if (entry.first == key)
        return &entry.second;

    return nullptr;
  }

  // Remove a entrada de chave 'key', se ela existir. Não faz nada se a
  // chave não estiver na tabela. Já implementada.
  void remove(const Key &key)
  {
    auto &bucket = m_buckets[bucket_index(key)];

    for (auto it = bucket.begin(); it != bucket.end(); ++it)
    {
      if (it->first == key)
      {
        bucket.erase(it);
        return;
      }
    }
  }

  size_t bucket_count() const { return BUCKET_COUNT; }
};

} // namespace ht

#endif // HASHTABLE_H
