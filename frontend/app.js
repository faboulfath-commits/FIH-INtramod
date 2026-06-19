const userKey = 'esisa_user';

const welcomeTitle = document.getElementById('welcomeTitle');
const roleDescription = document.getElementById('roleDescription');
const roleBadge = document.getElementById('roleBadge');
const userName = document.getElementById('userName');
const summaryAbsences = document.getElementById('summaryAbsences');
const summaryBalance = document.getElementById('summaryBalance');
const studentPanel = document.getElementById('studentPanel');
const profPanel = document.getElementById('profPanel');
const adminPanel = document.getElementById('adminPanel');
const sharedEvents = document.getElementById('sharedEvents');
const studentEventList = document.getElementById('studentEventList');
const timetableList = document.getElementById('timetableList');
const moduleList = document.getElementById('moduleList');
const profStudentTableBody = document.getElementById('profStudentTableBody');
const profScheduleList = document.getElementById('profScheduleList');
const professorList = document.getElementById('professorList');
const profEventsList = document.getElementById('profEventsList');
const adminStudentTableBody = document.getElementById('adminStudentTableBody');
const adminProfessorList = document.getElementById('adminProfessorList');
const adminEventsList = document.getElementById('adminEventsList');
const adminStudentForm = document.getElementById('adminStudentForm');
const adminStudentName = document.getElementById('adminStudentName');
const adminStudentEmail = document.getElementById('adminStudentEmail');
const adminStudentPassword = document.getElementById('adminStudentPassword');
const adminStudentParent = document.getElementById('adminStudentParent');
const adminStudentBalance = document.getElementById('adminStudentBalance');
const saveStudentButton = document.getElementById('saveStudentButton');
const cancelStudentForm = document.getElementById('cancelStudentForm');
const adminEventForm = document.getElementById('adminEventForm');
const adminEventTitle = document.getElementById('adminEventTitle');
const adminEventDescription = document.getElementById('adminEventDescription');
const adminEventDate = document.getElementById('adminEventDate');
const adminEventShared = document.getElementById('adminEventShared');
const saveEventButton = document.getElementById('saveEventButton');
const cancelEventForm = document.getElementById('cancelEventForm');
const logoutBtn = document.getElementById('logoutBtn');
const refreshStudentData = document.getElementById('refreshStudentData');
const refreshProfData = document.getElementById('refreshProfData');
const refreshAdminData = document.getElementById('refreshAdminData');
const addStudentButton = document.getElementById('addStudentButton');
const addEventButton = document.getElementById('addEventButton');

function getStoredUser() {
  try {
    return JSON.parse(localStorage.getItem(userKey));
  } catch {
    return null;
  }
}

function clearUser() {
  localStorage.removeItem(userKey);
}

function redirectToLogin() {
  window.location.href = 'login.html';
}

function setHidden(element, hidden) {
  if (hidden) {
    element.classList.add('hidden');
  } else {
    element.classList.remove('hidden');
  }
}

function formatMoney(amount) {
  return `${amount.toFixed(2)} MAD`;
}

function renderSharedEvents(events) {
  if (!events || !events.length) {
    sharedEvents.innerHTML = '<p>Aucun événement partagé pour le moment.</p>';
    return;
  }

  sharedEvents.innerHTML = events
    .map(
      (event) => `
        <article class="event-card">
          <div class="event-card-header">
            <strong>${event.title}</strong>
            <span>${event.date}</span>
          </div>
          <p>${event.description}</p>
        </article>
      `
    )
    .join('');
}

function renderStudentDashboard(student) {
  roleBadge.textContent = 'Étudiant';
  userName.textContent = student.name;
  summaryAbsences.textContent = student.absences;
  summaryBalance.textContent = formatMoney(student.unpaid_balance);
  welcomeTitle.textContent = `Bienvenue, ${student.name}`;
  roleDescription.textContent = 'Consultez votre emploi du temps, le statut des modules, vos absences et votre solde.';

  timetableList.innerHTML = student.timetable
    .map((slot) => `<li><strong>${slot.day}</strong> — ${slot.course}</li>`)
    .join('');

  moduleList.innerHTML = student.modules
    .map(
      (module) => `<li>${module.name} — <span class="module-pill ${module.validated ? 'validated' : 'pending'}">${module.validated ? 'Validé' : 'À valider'}</span></li>`
    )
    .join('');
}

function renderEventsForStudent(events) {
  studentEventList.innerHTML = events
    .map((event) => `<li><strong>${event.title}</strong> — ${event.date}</li>`)
    .join('');
}

function renderProfStudents(students) {
  if (!students || !students.length) {
    profStudentTableBody.innerHTML = '<tr><td colspan="6">Aucun étudiant disponible.</td></tr>';
    return;
  }

  profStudentTableBody.innerHTML = students
    .map(
      (student) => `
        <tr>
          <td>${student.id}</td>
          <td>${student.name}</td>
          <td><input type="number" class="small-input" data-id="${student.id}" data-field="grade" value="${student.grade.toFixed(1)}" min="0" max="20" step="0.1"></td>
          <td><input type="number" class="small-input" data-id="${student.id}" data-field="absences" value="${student.absences}" min="0" step="1"></td>
          <td>${student.modules.map((module) => `<span class="module-pill ${module.validated ? 'validated' : 'pending'}">${module.name}</span>`).join(' ')}</td>
          <td><button class="secondary-button small-button" data-action="save" data-id="${student.id}">Enregistrer</button></td>
        </tr>
      `
    )
    .join('');
}

function renderProfessors(professors) {
  if (!professors || !professors.length) {
    professorList.innerHTML = '<p>Aucun professeur disponible.</p>';
    return;
  }

  professorList.innerHTML = professors
    .map(
      (prof) => `
        <article class="event-card">
          <div class="event-card-header">
            <strong>${prof.name}</strong>
            <span>${prof.phone}</span>
          </div>
          <p>Absences : ${prof.absences} • Paiement : ${formatMoney(prof.payment)}</p>
        </article>
      `
    )
    .join('');
}

function renderProfEvents(events) {
  if (!events || !events.length) {
    profEventsList.innerHTML = '<p>Aucun événement disponible.</p>';
    return;
  }

  profEventsList.innerHTML = events
    .map(
      (event) => `
        <article class="event-card event-admin-card">
          <div class="event-card-header">
            <strong>${event.title}</strong>
            <span>${event.date}</span>
          </div>
          <p>${event.description}</p>
          <div class="event-card-footer">
            <span class="event-status">${event.shared ? 'Partagé' : 'Privé'}</span>
            ${event.shared ? '' : `<button class="secondary-button small-button" data-action="share" data-id="${event.id}">Partager</button>`}
          </div>
        </article>
      `
    )
    .join('');
}

function renderProfSchedule(schedule) {
  if (!schedule || !schedule.length) {
    profScheduleList.innerHTML = '<li>Aucun emploi du temps disponible.</li>';
    return;
  }

  profScheduleList.innerHTML = schedule
    .map((slot) => `<li><strong>${slot.day}</strong> — ${slot.course}</li>`)
    .join('');
}

async function fetchJson(url, options = {}) {
  const response = await fetch(url, options);
  if (!response.ok) {
    return { ok: false, error: `HTTP ${response.status}` };
  }
  return response.json();
}

async function loadStudentData(user) {
  const profile = await fetchJson(`/api/me?email=${encodeURIComponent(user.email)}`);
  if (!profile.ok) {
    redirectToLogin();
    return;
  }

  const studentId = profile.user.studentId;
  const studentResponse = await fetchJson(`/api/student/${encodeURIComponent(studentId)}`);
  if (!studentResponse.ok) {
    document.body.insertAdjacentHTML('beforeend', '<p class="error-banner">Impossible de charger les informations étudiantes.</p>');
    return;
  }

  const eventsResponse = await fetchJson('/api/events?role=student');
  if (!eventsResponse.ok) {
    document.body.insertAdjacentHTML('beforeend', '<p class="error-banner">Impossible de charger les événements.</p>');
    return;
  }

  renderStudentDashboard(studentResponse.student);
  renderEventsForStudent(eventsResponse.events);
  renderSharedEvents(eventsResponse.events);
}

async function loadProfData(user) {
  const studentsResponse = await fetchJson('/api/students');
  const professorsResponse = await fetchJson('/api/professors');
  const eventsResponse = await fetchJson('/api/events');

  if (studentsResponse.ok) {
    renderProfStudents(studentsResponse.students);
  }
  if (professorsResponse.ok) {
    renderProfessors(professorsResponse.professors);
    const currentProf = professorsResponse.professors.find((prof) => prof.email === user.email);
    renderProfSchedule(currentProf ? currentProf.schedule : []);
  }
  if (eventsResponse.ok) {
    renderProfEvents(eventsResponse.events);
    renderSharedEvents(eventsResponse.events.filter((event) => event.shared));
  }
}

function renderAdminDashboard(students, professors, events) {
  if (!adminPanel) return;

  adminStudentTableBody.innerHTML = students
    .map(
      (student) => `
        <tr>
          <td>${student.id}</td>
          <td><input type="text" class="small-input" data-id="${student.id}" data-field="name" value="${student.name}"></td>
          <td><input type="number" class="small-input" data-id="${student.id}" data-field="unpaid_balance" value="${student.unpaid_balance.toFixed(2)}" min="0" step="0.01"></td>
          <td><input type="number" class="small-input" data-id="${student.id}" data-field="absences" value="${student.absences}" min="0" step="1"></td>
          <td><input type="text" class="small-input" data-id="${student.id}" data-field="parent_phone" value="${student.parent_phone || ''}"></td>
          <td>
            <button class="secondary-button small-button" data-action="saveStudent" data-id="${student.id}">Enregistrer</button>
            <button class="secondary-button small-button" data-action="deleteStudent" data-id="${student.id}">Supprimer</button>
          </td>
        </tr>
      `
    )
    .join('');

  const minPayment = 10000;
  adminProfessorList.innerHTML = professors
    .map(
      (prof) => `
        <article class="event-card">
          <div class="event-card-header">
            <strong>${prof.name}</strong>
            <span>${prof.phone}</span>
          </div>
          <p>Absences : ${prof.absences} • Paiement : ${formatMoney(prof.payment)}</p>
          <p class="prof-status">${prof.payment >= minPayment ? 'Paiement OK (≥ 10 000 DH)' : 'En dessous du minimum 10 000 DH'}</p>
        </article>
      `
    )
    .join('');

  adminEventsList.innerHTML = events
    .map(
      (event) => `
        <article class="event-card event-admin-card">
          <div class="event-card-header">
            <strong>${event.title}</strong>
            <span>${event.date}</span>
          </div>
          <p>${event.description}</p>
          <div class="event-card-footer">
            <span class="event-status">${event.shared ? 'Partagé' : 'Privé'}</span>
            <button class="secondary-button small-button" data-action="deleteEvent" data-id="${event.id}">Supprimer</button>
          </div>
        </article>
      `
    )
    .join('');
}

async function loadAdminData() {
  const studentsResponse = await fetchJson('/api/students');
  const professorsResponse = await fetchJson('/api/professors');
  const eventsResponse = await fetchJson('/api/events');

  if (studentsResponse.ok && professorsResponse.ok && eventsResponse.ok) {
    renderAdminDashboard(studentsResponse.students, professorsResponse.professors, eventsResponse.events);
    renderSharedEvents(eventsResponse.events.filter((event) => event.shared));
  }
}

async function deleteStudent(studentId) {
  await fetchJson(`/api/student/${encodeURIComponent(studentId)}`, {
    method: 'DELETE',
  });
}

async function deleteEvent(eventId) {
  await fetchJson(`/api/events/${encodeURIComponent(eventId)}`, {
    method: 'DELETE',
  });
}

function resetAdminStudentForm() {
  if (!adminStudentForm) return;
  adminStudentName.value = '';
  adminStudentEmail.value = '';
  adminStudentPassword.value = '';
  adminStudentParent.value = '';
  adminStudentBalance.value = '';
}

function showAdminStudentForm() {
  if (!adminStudentForm) return;
  adminStudentForm.classList.remove('hidden');
}

function hideAdminStudentForm() {
  if (!adminStudentForm) return;
  adminStudentForm.classList.add('hidden');
  resetAdminStudentForm();
}

async function submitNewStudent() {
  const name = adminStudentName.value.trim();
  const email = adminStudentEmail.value.trim();
  const password = adminStudentPassword.value.trim();
  const parent_phone = adminStudentParent.value.trim();
  const unpaid_balance = Number(adminStudentBalance.value) || 0;

  if (!name || !email || !password) {
    alert('Veuillez renseigner le nom, l\'email et le mot de passe.');
    return;
  }

  await fetchJson('/api/students', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ name, email, password, parent_phone, unpaid_balance, timetable: [], modules: [] }),
  });
  hideAdminStudentForm();
  await loadAdminData();
}

function resetAdminEventForm() {
  if (!adminEventForm) return;
  adminEventTitle.value = '';
  adminEventDescription.value = '';
  adminEventDate.value = '';
  adminEventShared.checked = false;
}

function showAdminEventForm() {
  if (!adminEventForm) return;
  adminEventForm.classList.remove('hidden');
}

function hideAdminEventForm() {
  if (!adminEventForm) return;
  adminEventForm.classList.add('hidden');
  resetAdminEventForm();
}

async function submitNewEvent() {
  const title = adminEventTitle.value.trim();
  const description = adminEventDescription.value.trim();
  const date = adminEventDate.value;
  const shared = adminEventShared.checked;

  if (!title || !description || !date) {
    alert('Veuillez renseigner le titre, la description et la date.');
    return;
  }

  await fetchJson('/api/events', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ title, description, date, shared }),
  });
  hideAdminEventForm();
  await loadAdminData();
}

async function updateStudent(studentId, data) {
  await fetchJson(`/api/student/${encodeURIComponent(studentId)}`, {
    method: 'PUT',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(data),
  });
}

async function shareEvent(eventId) {
  await fetchJson(`/api/events/${encodeURIComponent(eventId)}/share`, {
    method: 'POST',
  });
}

function attachProfInteractions() {
  profStudentTableBody.addEventListener('click', async (event) => {
    const button = event.target.closest('button[data-action="save"]');
    if (!button) return;

    const studentId = button.dataset.id;
    const row = button.closest('tr');
    const gradeInput = row.querySelector('input[data-field="grade"]');
    const absencesInput = row.querySelector('input[data-field="absences"]');

    await updateStudent(studentId, {
      grade: Number(gradeInput.value),
      absences: Number(absencesInput.value),
    });
    await loadProfData(getStoredUser());
  });
}

if (logoutBtn) {
  logoutBtn.addEventListener('click', () => {
    clearUser();
    redirectToLogin();
  });
}

if (refreshStudentData) {
  refreshStudentData.addEventListener('click', () => {
    const user = getStoredUser();
    if (user) {
      loadStudentData(user);
    }
  });
}

if (refreshProfData) {
  refreshProfData.addEventListener('click', () => {
    const user = getStoredUser();
    if (user) {
      loadProfData(user);
    }
  });
}

if (refreshAdminData) {
  refreshAdminData.addEventListener('click', loadAdminData);
}

if (addStudentButton) {
  addStudentButton.addEventListener('click', showAdminStudentForm);
}

if (saveStudentButton) {
  saveStudentButton.addEventListener('click', submitNewStudent);
}

if (cancelStudentForm) {
  cancelStudentForm.addEventListener('click', hideAdminStudentForm);
}

if (addEventButton) {
  addEventButton.addEventListener('click', showAdminEventForm);
}

if (saveEventButton) {
  saveEventButton.addEventListener('click', submitNewEvent);
}

if (cancelEventForm) {
  cancelEventForm.addEventListener('click', hideAdminEventForm);
}
adminStudentTableBody.addEventListener('click', async (event) => {
  const saveButton = event.target.closest('button[data-action="saveStudent"]');
  if (saveButton) {
    const studentId = saveButton.dataset.id;
    const row = saveButton.closest('tr');
    const nameInput = row.querySelector('input[data-field="name"]');
    const balanceInput = row.querySelector('input[data-field="unpaid_balance"]');
    const absencesInput = row.querySelector('input[data-field="absences"]');
    const parentInput = row.querySelector('input[data-field="parent_phone"]');

    await updateStudent(studentId, {
      name: nameInput.value,
      unpaid_balance: Number(balanceInput.value),
      absences: Number(absencesInput.value),
      parent_phone: parentInput.value,
    });
    await loadAdminData();
    return;
  }

  const deleteButton = event.target.closest('button[data-action="deleteStudent"]');
  if (!deleteButton) return;
  await deleteStudent(deleteButton.dataset.id);
  await loadAdminData();
});
adminEventsList.addEventListener('click', async (event) => {
  const button = event.target.closest('button[data-action="deleteEvent"]');
  if (!button) return;
  await deleteEvent(button.dataset.id);
  await loadAdminData();
});

async function initializeDashboard() {
  const user = getStoredUser();
  if (!user) {
    redirectToLogin();
    return;
  }

  roleBadge.textContent = user.role === 'admin' ? 'Direction' : user.role === 'prof' ? 'Professeur' : 'Étudiant';
  userName.textContent = user.name;
  welcomeTitle.textContent = `Bienvenue, ${user.name}`;
  roleDescription.textContent = user.role === 'student'
    ? 'Consultez votre emploi du temps, les validations de modules, vos absences et le solde étudiant.'
    : user.role === 'prof'
      ? 'Modifiez les notes, les absences, validez les modules et partagez les événements avec les étudiants.'
      : 'Supervisez les soldes, gérez les absences et pilotez les événements ESISA.';

  setHidden(studentPanel, user.role !== 'student');
  setHidden(profPanel, user.role !== 'prof');
  setHidden(adminPanel, user.role !== 'admin');

  if (user.role === 'student') {
    await loadStudentData(user);
  } else if (user.role === 'prof') {
    await loadProfData(user);
    attachProfInteractions();
  } else if (user.role === 'admin') {
    await loadAdminData();
  }
}

initializeDashboard();
