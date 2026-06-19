const noteInput = document.getElementById('note-input');
const addNoteButton = document.getElementById('add-note');
const loadNotesButton = document.getElementById('load-notes');
const notesList = document.getElementById('notes-list');
const aiInput = document.getElementById('ai-input');
const askAiButton = document.getElementById('ask-ai');
const aiResponse = document.getElementById('ai-response');

async function requestJSON(url, options) {
  const response = await fetch(url, {
    headers: { 'Content-Type': 'application/json' },
    ...options,
  });
  return response.json();
}

addNoteButton.addEventListener('click', async () => {
  const value = noteInput.value.trim();
  if (!value) return;
  addNoteButton.disabled = true;
  const result = await requestJSON('/api/add', { method: 'POST', body: JSON.stringify({ message: value }) });
  addNoteButton.disabled = false;

  if (result.ok) {
    notesList.textContent = result.output || `Note ajoutée : ${value}`;
  } else {
    notesList.textContent = result.response || result.fallback || `Erreur : ${result.error}`;
  }
  noteInput.value = '';
});

loadNotesButton.addEventListener('click', async () => {
  notesList.textContent = 'Chargement des notes...';
  const result = await requestJSON('/api/notes', { method: 'GET' });
  if (result.ok) {
    notesList.textContent = result.notes.join('\n');
  } else {
    notesList.textContent = result.notes.join('\n');
  }
});

askAiButton.addEventListener('click', async () => {
  const question = aiInput.value.trim();
  if (!question) return;
  aiResponse.textContent = 'Envoi de la question à l’IA...';
  askAiButton.disabled = true;

  const result = await requestJSON('/api/ask', { method: 'POST', body: JSON.stringify({ question }) });
  askAiButton.disabled = false;

  if (result.ok) {
    aiResponse.textContent = result.response;
  } else {
    aiResponse.textContent = result.response || `Erreur : ${result.error}`;
  }
  aiInput.value = '';
});
