# Bugs e limitações encontradas durante o projeto

Registro de problemas encontrados durante testes manuais do projeto, com status de cada um.

---

## Resolvidos

### 1. `remove_from_queue` -> typo `being()` em vez de `begin()`
- **Onde:** `msession.cpp`, dentro de `remove_from_queue`
- **Sintoma:** erro de compilação -> `'class std::vector<...>' has no member named 'being'`
- **Causa:** erro de digitação na hora de escrever `m_queue->begin()`
- **Status:** Corrigido

### 2. `search_library` -> variável `result` fora de escopo
- **Onde:** `msession.cpp`, dentro de `search_library`
- **Sintoma:** erro de compilação -> `'result' was not declared in this scope`
- **Causa:** a declaração `std::vector<std::shared_ptr<Music>> result;` ficou fora de ordem/faltando antes do laço `for`
- **Status:** Corrigido

### 3. `search_library` -> busca por título não retornava resultados
- **Onde:** `msession.cpp`, dentro de `search_library`
- **Sintoma:** buscar um título existente (ex.: `comedorcobra`) não retornava nada, mesmo estando na biblioteca; busca vazia funcionava normalmente
- **Causa:** o `std::transform` que deveria deixar `lower_title` minúsculo estava, por engano, aplicando `::tolower` em `lower_query` de novo (copy-paste). `lower_title` nunca era convertido, então comparação de `find()` falhava contra títulos com maiúsculas (ex.: `"ComedorCobra"` vs. query `"comedorcobra"`)
- **Status:*Corrigido -> trocado o alvo do `transform` de `lower_query` para `lower_title`

---

## Limitações conhecidas (não são bugs do código escrito, comportamento esperado do escopo atual)

### 4. Música não avança automaticamente ao terminar
- **Sintoma:** quando uma faixa termina de tocar, o player simplesmente para -> não avança pra próxima da fila nem repete
- **Causa:** `MPlayer::play()` sai do loop de streaming quando o arquivo acaba, e nada chama `advance_track()` automaticamente depois disso
- **Status:** Não implementado

### 5. Remover a música que está tocando não para o áudio
- **Sintoma:** ao apertar `d` (remover da fila) numa música que está tocando no momento, ela é removida da fila (dado limpo corretamente, `m_current` resetado) mas o áudio continua tocando até acabar sozinho
- **Causa:** `remove_from_queue` limpa a referência lógica (`m_current`), mas não existe chamada pra `stop_track()`/parar o hardware de áudio nesse fluxo
- **Status:** Não implementado

### 6. Filtro por gênero existe no backend mas não está acessível na UI
- **Sintoma:** não há tecla de atalho ou opção de menu pra filtrar a biblioteca por gênero
- **Causa:** `MSession::get_genres()` e `MSession::get_by_genre()` estão implementados e funcionais, mas `window.cpp` nunca os chama em nenhum componente da interface
- **Status:**Feature parcialmente implementada, não conectada à UI

---

## Notas de ambiente usado (Windows / MSYS2 UCRT64)

- Projeto compila normalmente via MSYS2 UCRT64, com:
  ```
  pacman -S mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-libao mingw-w64-ucrt-x86_64-mpg123 mingw-w64-ucrt-x86_64-gcc git
  ```
- `file(COPY assets ...)` no `CMakeLists.txt` só roda durante `cmake ..` (configuração), não durante `cmake --build .`. Ao editar `database.csv` ou adicionar `.mp3` novos, é necessário rodar `cmake ..` de novo antes de `./petmpc.exe` pra que a pasta `assets/` da build seja atualizada.