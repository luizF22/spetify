#include "msession.hpp"
#include "sortingLib/sorting.hpp"
#include <string>
#include <algorithm>
#include <format>
#include <fstream>
#include <future>
#include <memory>
#include <random>
#include <sstream>

bool cmp_lib_by_title(const std::shared_ptr<Music> &,
                      const std::shared_ptr<Music> &);

bool cmp_lib_by_duration(const std::shared_ptr<Music> &,
                         const std::shared_ptr<Music> &);

bool cmp_queue_by_title(const std::weak_ptr<Music> &,
                        const std::weak_ptr<Music> &);

bool cmp_queue_by_duration(const std::weak_ptr<Music> &,
                           const std::weak_ptr<Music> &);

u8 MSession::init()
{
  std::string line, path = ASSETS_STR + "database.csv";
  m_database = std::make_unique<std::unordered_set<std::shared_ptr<Music>>>();
  m_queue = std::make_unique<std::vector<std::weak_ptr<Music>>>();
  m_player = std::make_unique<MPlayer>();

  std::ifstream ifstream(path);
  if (!ifstream.is_open())
  {
    std::cerr << std::format("couldn't find the database file '{}' \n", path);
    return EXIT_FAILURE;
  }

  while (std::getline(ifstream, line))
  {
    if (line.empty())
      continue;

    std::stringstream ss_buf;
    ss_buf << line;
    std::string t, g, d, y;
    if (std::getline(ss_buf, t, ',') && std::getline(ss_buf, g, ',') &&
        std::getline(ss_buf, d, ',') && std::getline(ss_buf, y, ','))
    {
      float f = std::stof(d);
      u16 u = std::stoi(y);

      auto new_music = std::make_shared<Music>(++m_last_id, std::move(t),
                                               std::move(g), f, u);
      m_database->insert(std::move(new_music));
    }
  }

  // =============================================================================
  // [MISSÃO 5.3 - INÍCIO: Índice título -> música (revisão do Dia 4)]
  // =============================================================================

  //m_database é um uniqueptr, usar * vai abri-lo p pegar o unordered_set de vdd
  //usa o for each, guardando cada elemento no music apenas por ref
  //esses music vão ser um shared_ptr<Music>, ptr inteligent pra musica
  for (const auto &music : *m_database) {
      //m_index é um mapa vazio (no hpp)
      //já q music é ptr pra Music, usa -> (e n .) pra acessar oq tem dentro, e title pega a str do titulo
      m_index[music->title] = music;
      //se 2 músicas com msm nome entrarem? substitui
      //a última entra e a primeira sai, apesar de existir na database (fica invisiveus pra m_index)
  }

  // =============================================================================
  // [MISSÃO 5.3 - FIM]
  // =============================================================================

  // =============================================================================
  // [MISSÃO 5.2 - INÍCIO: Índice gênero -> músicas (revisão do Dia 4)]
  // =============================================================================

  for (const auto &music : *m_database) {
    //diff do 5.3, genre index é unordered map string... cada genero guarda uma lista de músicas, n uma única
    //ent, ao inves de = valor, q sobrescreve, usa o push back pra criar espaço e jogar pro fim da lista
    m_genre_index[music->genre].push_back(music);
    //genreindex acessa o vec daquele genero
    //agr pq precisamos do pushback aqui e n no 5.3?
    //m_index, cada titulo é unico, 1 chave -> 1 música, por isso = valor (subs) basta, tem só 1 negocio pra guardar ali
    //genre_index é um gênero compartilhado por várias músicas, tipo m_genre_index[progressive metalcore] podem ter 10 musicas
    //=> fazer isso = music (substituir), cada nova música do msm genêro apaga a que já tinha, pushback acumula ao invés de subs
  }

  // =============================================================================
  // [MISSÃO 5.2 - FIM]
  // =============================================================================

  return 0;
}

void MSession::add_to_queue(u8 id)
{
  std::weak_ptr<Music> music;

  for (auto it = m_database->begin(); it != m_database->end(); it++)
    if (it->get()->id == id)
      music = *it;

  if (music.lock())
  {
    m_queue->emplace_back(music);
  }
  else
    std::cout << "Música não encontrada. \n";
}

void MSession::add_to_queue(const std::shared_ptr<Music> ptr)
{
  m_queue->emplace_back(ptr);
}

void MSession::clear_queue()
{
  m_queue->clear();
  m_current.reset();
}

// =============================================================================
// [MISSÃO 3.1 - INÍCIO: Remoção de uma música específica da fila]
// =============================================================================

void MSession::remove_from_queue(size_t index)
{
  //se index for maior/igual ao tamanho, sai da func sem fazer nada, proteção pra n acessar pos inexistente
  if (index >= m_queue->size()) return;//fila tem 3 muiscas, indices validos = 0, 1, 2 e aí pedir indice 3+ seria inválido
  //m_current e cada item do m_queue são weak_ptr, pra usar tem q travarm, oq devolve um shared_ptr (ou vazi se a música já foi deletada)
  //(n me garanto nessa parte de cima, claude q me explicou)
  auto current_locked = m_current.lock();
  auto target_locked = m_queue->at(index).lock();
  //comparando os dois shared, se os 2 existirem e apontarem pra msm musica, a musica q vc tá removendo é a q está tocando AGORA
  //se for o caso, m_current.lock() limpa a ref, se n o player ficaria tocando uma música q n tá mais na fila (ref fantasma)
  //(importante checar cada um separado antes de == pra garantir q ambos são ref válidas e reais, evita um "vazio == vazio" de funcionar)
  if (current_locked && target_locked && current_locked == target_locked) { m_current.reset(); }
  m_queue->erase(m_queue->begin() + index); //m_queue->being() é iterador apontando pro inicio do vetor
  //a soma desloca o iterador index pra posições a frente => aponta pro elemento q queremos remover
  //o .erase remove o elemento naquela posiçao (e aí acaba deslocando toda a fila 1 pra trás)
  //(uso pro caralho no tower defense)

}

// =============================================================================
// [MISSÃO 3.1 - FIM]
// =============================================================================

void MSession::sort_queue(sort_criteria crit)
{
  if (crit == sort_criteria::TITLE)
  {
    sa::insertion_sort(m_queue->data(), m_queue->data() + m_queue->size(),
                       cmp_queue_by_title);
  }
  else if (crit == sort_criteria::DURATION)
  {
    sa::insertion_sort(m_queue->data(), m_queue->data() + m_queue->size(),
                       cmp_queue_by_duration);
  }
}

std::vector<std::shared_ptr<Music>> MSession::sort_library(sort_criteria crit)
{
  std::vector<std::shared_ptr<Music>> vec(m_database->begin(),
                                          m_database->end());

  if (crit == sort_criteria::TITLE)
    sa::insertion_sort(vec.data(), vec.data() + vec.size(), cmp_lib_by_title);

  else if (crit == sort_criteria::DURATION)
    sa::insertion_sort(vec.data(), vec.data() + vec.size(),
                       cmp_lib_by_duration);

  return vec;
}

// =============================================================================
// [MISSÃO 2.1 - INÍCIO: Busca Linear por substring no título]
// =============================================================================

std::vector<std::shared_ptr<Music>> MSession::search_library(const std::string &query)
{
  // encontra a substring -- é assim que você sabe se deve incluir a
  // música no resultado.
  std::string lower_query = query;//p n alterar o param original de query
  //(inicio, fim, destino, função) aplica uma func em cada caractere do intervalo, (o tolower em cada letra) escrevendo o resultado
  //de volta no proprio query
  std::transform(lower_query.begin(), lower_query.end(), lower_query.begin(), ::tolower);
  std::vector<std::shared_ptr<Music>> result;
  for (const auto &music : *m_database) {
    //msm lógica pra de cima, pega titulo da musica atual e deixa minusculo
    //se n a comparação ignorando caixa n funciona nos 2 lados
    //além de q se usar music->title direto, pode corromper o arquivo (eu ach)
    std::string lower_title = music->title;
    std::transform(lower_title.begin(), lower_title.end(), lower_title.begin(), ::tolower);
    //o .find(substring) vai procurar o lower_query em lower_title (aqui no caso)
    //se n achar, retorna um valor de string npos
    //=> != significa "achou em algum lugar", e aí a musica entra no result
    if (lower_title.find(lower_query) != std::string::npos) {
      result.push_back(music);
      //se o user digitar uma string vazia ""?
      //sempre retorna 0 pra qualquer titulo
      // 0 != npos é verdadeiro e aí td musica do banco entra no result
      //em resumo, tds os resultados voltam já q string vazia combina com td
    } 
  }
  return result;
}

// =============================================================================
// [MISSÃO 2.1 - FIM]
// =============================================================================

// =============================================================================
// [MISSÃO 2.2 - INÍCIO: Busca Binária por título exato]
// =============================================================================

long MSession::binary_search_library(
    const std::vector<std::shared_ptr<Music>> &sorted,
    const std::string &title) const
{
//low e high marcam o intervalo da respsota
  long low = 0;
  long high = static_cast<long>(sorted.size()) - 1;
  while (low <= high) {
    //enquanto ainda tiver um intervalo pra buscar, a gente calc o meio
    //deixa o low somando a frente da conta q quero msm é bom pq evita overflow de vetores gigantes (dificil acontecer aqui mas sla, vi na net)
    long mid = low + (high - low) / 2;
    //vamo pegar o titulo do elemento do meio
    const std::string &mid_title = sorted[static_cast<size_t>(mid)]->title;
    if (mid_title == title) {//for igual ao q procuramos, achou e ai retorna a posioção
      return mid;
    }
    else if (mid_title < title) { //se for menor (alfabeticamente) que o que procuramos -> tá na metade direita, move low pra antes do mei
      low = mid + 1;
    }
    else { high = mid - 1; }//metade esquerda, move high pra antes do meio
  }
  //se saiu do laço e n achou nada ent tome
  return -1;
  //agr se sorted tiver 1 unico elemento e ele n for oq ele procura, while vai rodar ... antes de retornar -1. quantas?
  //(sorted.size() == 1, oq é estranho pois uma lista de uma única música, mas pode haver essa situação eu acho sla)
  //no caso, low e high seriam 0, entra no laço (mid tbm vai ser 0 de quebra)
  //sorted[0]->title, n é igual (n é o elemento certo)
  //caindo em algum dos outros casos, low = 1 ou high = -1, de td jeito vai sair do laço já q 1 > 0 e 0 > -1
  //ou seja, rodou 1 unica vez
}

// =============================================================================
// [MISSÃO 2.2 - FIM]
// =============================================================================

void MSession::shuffle_queue()
{
  auto rng = std::default_random_engine{};
  std::shuffle(std::begin(*m_queue), std::end(*m_queue), rng);
}

void MSession::async_play(const std::string &title)
{
  m_stop.store(true);
  if (m_play_thread.joinable())
    m_play_thread.join();

  m_stop.store(false);
  m_play_thread = std::thread([this, title] { this->play(title); });
}

void MSession::save_queue()
{
  std::ofstream queue_file("assets/queue.txt");
  auto first = get_queue().begin();
  auto last = get_queue().end();

  while (first != last)
  {
    queue_file << first->lock()->title << '\n';
    first++;
  }

  queue_file.close();
}

std::string MSession::load_queue()
{
  std::ifstream queue_file("assets/queue.txt");
  if (!queue_file.is_open()) {return "Não foi possível ler a fila salva.";}
  clear_queue();
  
  std::string s;

  while(std::getline(queue_file, s))
  {
    // Missão 5.3: depois que m_index estiver preenchido (ver init()),
    // troque a busca abaixo por uma consulta direta em m_index -- em vez
    // de varrer m_database inteiro pra cada linha do arquivo, procure 's'
    // com m_index.find(s) e confira contra m_index.end(). Se a música
    // salva não existir mais na biblioteca, pule a linha em vez de travar.
    auto music_it = std::find_if(get_database().begin(),
                                          get_database().end(),
                                          [&s](std::shared_ptr<Music> ptr)
                                          { return ptr->title == s; });
    add_to_queue(*music_it);
  }
  queue_file.close();
  return "Fila carregada do arquivo.";
}

bool MSession::play(const std::string &title)
{
  if (m_queue->empty())
  {
    return false;
  }

  auto duplicate = *m_queue;
  auto it = std::find_if(duplicate.begin(), duplicate.end(),
                         [&](std::weak_ptr<Music> ptr)
                         {
                           if (auto m = ptr.lock())
                           {
                             if (m->title == title)
                               return true;
                           }
                           return false;
                         });

  if (it == duplicate.end())
  {
    return false;
  }

  m_paused.store(false);
  m_stop.store(false);
  while (it != duplicate.end())
  {
    if (m_stop.load())
      break;
    if (auto m = it->lock())
    {
      m_current = m;
      m_player->music(m->get_path().c_str());
      m_player->play(m_paused, m_stop);
    }

    it++;
  }

  return true;
}

bool MSession::is_paused() { return m_paused.load(); }

bool MSession::toggle_paused()
{
  m_paused.store(!m_paused.load());
  return m_paused.load();
}

void MSession::stop_track() { m_stop.store(true); }

bool MSession::advance_track()
{
  if (auto music = m_current.lock())
  {
    for (auto m_it = m_queue->begin(); m_it != m_queue->end(); m_it++)
    {
      if (auto it = m_it->lock())
      {
        if (it == music && m_it + 1 != m_queue->end())
        {
          // Infra da Missão 3.2: registra a música atual no histórico
          // antes de trocar pra próxima, pra que rewind_to_history() (ver
          // abaixo) tenha o que desempilhar depois.
          m_history.push(music->title);
          async_play((m_it + 1)->lock()->title);
          return true;
        }
      }
    }
  }

  return false;
}

bool MSession::rewind_track()
{
  if (auto music = m_current.lock())
  {
    for (auto m_it = m_queue->begin(); m_it != m_queue->end(); m_it++)
    {
      if (auto it = m_it->lock())
      {
        if (it == music && m_it != m_queue->begin())
        {
          async_play((m_it - 1)->lock()->title);
          return true;
        }
      }
    }
  }
  return false;
}

// =============================================================================
// [MISSÃO 3.2 - INÍCIO: Voltar pra música anterior usando o histórico (Pilha)]
// =============================================================================

bool MSession::rewind_to_history()
{
  if (m_history.empty()) return false; //se n tem nd no histórico, ent n há p onde voltar
  std::string title = m_history.top();//p guardar o valor do topo numa variavesss 
  m_history.pop();//agr pd remover
  async_play(title);//toca a musica
  return true;//sucessss
}

// =============================================================================
// [MISSÃO 3.2 - FIM]
// =============================================================================

std::weak_ptr<Music> &MSession::get_current() { return m_current; }

const std::string MSession::get_queue_size_msg()
{
  return m_queue->size() == 0
             ? "Fila vazia."
             : std::format("Tamanho da fila: {}", m_queue->size());
}

const std::unordered_set<std::shared_ptr<Music>> &MSession::get_database() const
{
  return *m_database;
};

const std::vector<std::weak_ptr<Music>> &MSession::get_queue() const
{
  return *m_queue;
}

// Missão 5.2: depois que m_genre_index estiver preenchido (ver init()),
// estas duas funções te dão acesso a ele pronto pra uso pela UI (uma
// lista de gêneros disponíveis, e as músicas de um gênero específico).
// Não precisam de laços de busca -- é só consultar o mapa.
std::vector<std::string> MSession::get_genres() const
{
  std::vector<std::string> genres;
  for (const auto &[genre, musics] : m_genre_index)
    genres.push_back(genre);
  return genres;
}

std::vector<std::shared_ptr<Music>>
MSession::get_by_genre(const std::string &genre) const
{
  auto it = m_genre_index.find(genre);
  if (it == m_genre_index.end())
    return {};
  return it->second;
}

bool cmp_lib_by_title(const std::shared_ptr<Music> &m1,
                      const std::shared_ptr<Music> &m2)
{
  if (!m1 || !m2)
    return m1 != nullptr;
  return m1->title < m2->title;
}

bool cmp_lib_by_duration(const std::shared_ptr<Music> &m1,
                         const std::shared_ptr<Music> &m2)
{
  if (!m1 || !m2)
    return m1 != nullptr;
  return m1->duration < m2->duration;
}

bool cmp_queue_by_title(const std::weak_ptr<Music> &m1,
                        const std::weak_ptr<Music> &m2)
{
  auto l1 = m1.lock();
  auto l2 = m2.lock();
  if (l1 && l2)
    return l1->title < l2->title;
  return l1 != nullptr;
}

bool cmp_queue_by_duration(const std::weak_ptr<Music> &m1,
                           const std::weak_ptr<Music> &m2)
{
  auto l1 = m1.lock();
  auto l2 = m2.lock();
  if (l1 && l2)
    return l1->duration < l2->duration;
  return l1 != nullptr;
}
