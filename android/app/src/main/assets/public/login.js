const loginForm = document.getElementById('loginForm');
const errorMessage = document.getElementById('loginError');

loginForm.addEventListener('submit', async (event) => {
  event.preventDefault();
  errorMessage.textContent = '';

  const email = document.getElementById('email').value.trim();
  const password = document.getElementById('password').value.trim();

  try {
    const response = await fetch('/api/login', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ email, password }),
    });

    const result = await response.json();
    if (!result.ok) {
      errorMessage.textContent = result.error || 'Échec de la connexion.';
      return;
    }

    localStorage.setItem('esisa_user', JSON.stringify(result.user));
    window.location.href = 'index.html';
  } catch (err) {
    errorMessage.textContent = 'Impossible de se connecter au serveur.';
  }
});
