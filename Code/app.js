import { api, setToken, getToken } from './api.js';

const state = { user: null, activeDatasetId: null, search: '', searchField: 'all', sortField: 'arrivalTime', sortOrder: 'ASC' };
const $ = (id) => document.getElementById(id);
const pad2 = n => String(n).padStart(2, '0');

function formatDateTime(ms) {
  const d = new Date(ms);
  return `${pad2(d.getDate())}.${pad2(d.getMonth() + 1)}.${d.getFullYear()} ${pad2(d.getHours())}:${pad2(d.getMinutes())}`;
}
function toDateTimeLocal(ms) {
  const d = new Date(ms);
  return `${d.getFullYear()}-${pad2(d.getMonth() + 1)}-${pad2(d.getDate())}T${pad2(d.getHours())}:${pad2(d.getMinutes())}`;
}
function fromDateTimeLocal(value) { return value ? new Date(value).getTime() : 0; }
function el(tag, props = {}, children = []) {
  const node = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) {
    if (k === 'text') node.textContent = v;
    else if (k === 'class') node.className = v;
    else if (k === 'onclick') node.addEventListener('click', v);
    else if (k === 'html') node.innerHTML = v;
    else if (v !== null && v !== undefined) node.setAttribute(k, v);
  }
  children.forEach(c => node.appendChild(c));
  return node;
}

function toast(message, type = 'info') {
  const node = el('div', { class: `toast ${type}`, text: message });
  $('toastContainer').appendChild(node);
  setTimeout(() => { node.classList.add('hiding'); node.addEventListener('animationend', () => node.remove(), { once: true }); }, 3200);
}

let modalCloseHandler = null;
function openModal({ title, bodyBuilder, footerBuilder, onClose }) {
  modalCloseHandler = onClose || null;
  $('modalTitle').textContent = title;
  $('modalBody').innerHTML = ''; $('modalFooter').innerHTML = '';
  bodyBuilder($('modalBody'));
  if (footerBuilder) footerBuilder($('modalFooter'));
  $('modalBackdrop').hidden = false;
}
function closeModal() {
  $('modalBackdrop').hidden = true;
  if (modalCloseHandler) { const cb = modalCloseHandler; modalCloseHandler = null; cb(); }
}
$('modalCloseBtn').addEventListener('click', closeModal);
$('modalBackdrop').addEventListener('click', (e) => { if (e.target === $('modalBackdrop')) closeModal(); });
document.addEventListener('keydown', (e) => { if (e.key === 'Escape' && !$('modalBackdrop').hidden) closeModal(); });

// ИСПРАВЛЕННАЯ функция подтверждения
function confirmDialog(title, message, confirmText = 'УДАЛИТЬ') {
  return new Promise(resolve => {
    $('modalTitle').textContent = title;
    const body = $('modalBody');
    const footer = $('modalFooter');
    body.innerHTML = '';
    footer.innerHTML = '';
    
    body.appendChild(el('p', { text: message, style: 'margin:0;font-size:13px;' }));

    const btnCancel = el('button', { class: 'btn btn-ghost', text: 'ОТМЕНА' });
    const btnConfirm = el('button', { class: 'btn btn-danger', text: confirmText });

    btnCancel.addEventListener('click', () => {
      $('modalBackdrop').hidden = true;
      resolve(false);
    });

    btnConfirm.addEventListener('click', () => {
      $('modalBackdrop').hidden = true;
      resolve(true);
    });

    footer.appendChild(btnCancel);
    footer.appendChild(btnConfirm);
    $('modalBackdrop').hidden = false;
  });
}

function showLogin() { $('loginScreen').hidden = false; $('mainScreen').hidden = true; }
function showMain() {
  $('loginScreen').hidden = true; $('mainScreen').hidden = false;
  const isAdmin = state.user && state.user.role === 1;
  document.querySelectorAll('.admin-only').forEach(node => { node.hidden = !isAdmin; });
  $('userChip').textContent = state.user ? `${state.user.login} · ${isAdmin ? 'АДМИН' : 'ПОЛЬЗОВАТЕЛЬ'}` : '';
}

$('loginForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const login = $('loginInput').value.trim(); const password = $('passwordInput').value;
  $('loginError').hidden = true;
  try {
    const res = await api.login(login, password);
    setToken(res.token); state.user = res.user; $('passwordInput').value = '';
    await enterApp();
  } catch (err) { $('loginError').textContent = err.message; $('loginError').hidden = false; }
});
$('logoutBtn').addEventListener('click', async () => {
  try { await api.logout(); } catch {}
  setToken(''); state.user = null; state.activeDatasetId = null; showLogin();
});

async function enterApp() { showMain(); await loadDatasets(); await loadRoutes(); }

document.querySelectorAll('.tab').forEach(tab => {
  tab.addEventListener('click', () => {
    const target = tab.dataset.tab;
    document.querySelectorAll('.tab').forEach(t => t.classList.toggle('active', t === tab));
    document.querySelectorAll('.tab-panel').forEach(p => p.hidden = true);
    $(`tab${target[0].toUpperCase() + target.slice(1)}`).hidden = false;
    if (target === 'users') loadUsers();
    if (target === 'datasets') loadDatasetsTable();
    if (target === 'data') loadRoutes();
  });
});

async function loadDatasets() {
  try {
    const list = await api.listDatasets(); const select = $('datasetSelect'); select.innerHTML = '';
    if (list.length === 0) { select.appendChild(el('option', { text: '— НЕТ ФАЙЛОВ ДАННЫХ —', value: '' })); state.activeDatasetId = null; return; }
    list.forEach(d => select.appendChild(el('option', { text: d.name, value: String(d.id) })));
    const saved = state.activeDatasetId; const exists = list.some(d => d.id === saved);
    state.activeDatasetId = exists ? saved : list[0].id; select.value = String(state.activeDatasetId);
    select.onchange = () => { state.activeDatasetId = Number(select.value) || null; loadRoutes(); };
  } catch (err) { toast(err.message, 'error'); }
}

async function loadDatasetsTable() {
  const body = $('datasetsBody'); body.innerHTML = ''; $('datasetsEmpty').hidden = true;
  let list; try { list = await api.listDatasets(); } catch (err) { toast(err.message, 'error'); return; }
  if (list.length === 0) { $('datasetsEmpty').hidden = false; return; }
  for (const d of list) {
    let count = '—'; try { count = (await api.countRoutes(d.id)).count; } catch {}
    const tr = document.createElement('tr');
    tr.appendChild(el('td', { text: d.id })); tr.appendChild(el('td', { text: d.name }));
    tr.appendChild(el('td', { text: formatDateTime(d.createdAt) })); tr.appendChild(el('td', { text: String(count) }));
    const actions = el('div', { class: 'row-actions' });
    actions.appendChild(el('button', { class: 'btn btn-ghost btn-sm', text: 'ОТКРЫТЬ', onclick: () => {
      state.activeDatasetId = d.id; document.querySelector('.tab[data-tab="data"]').click(); $('datasetSelect').value = String(d.id);
    }}));
    actions.appendChild(el('button', { class: 'btn btn-danger btn-sm', text: '×', title: 'Удалить файл данных', onclick: () => deleteDataset(d, count) }));
    const td = document.createElement('td'); td.className = 'actions-col'; td.appendChild(actions); tr.appendChild(td); body.appendChild(tr);
  }
}

async function deleteDataset(dataset, routeCount) {
  const ok = await confirmDialog('УДАЛЕНИЕ ФАЙЛА ДАННЫХ', `Вы действительно хотите удалить файл «${dataset.name}»? Вместе с ним будут удалены все рейсы (${routeCount}).`);
  if (!ok) return;
  try { await api.deleteDataset(dataset.id); toast('Файл данных удалён', 'success'); if (state.activeDatasetId === dataset.id) state.activeDatasetId = null; await loadDatasets(); await loadDatasetsTable(); await loadRoutes(); } catch (err) { toast(err.message, 'error'); }
}

$('addDatasetBtn').addEventListener('click', () => {
  openModal({
    title: 'НОВЫЙ ФАЙЛ ДАННЫХ',
    bodyBuilder(body) {
      const field = el('label', { class: 'field' }); field.appendChild(el('span', { text: 'ИМЯ ФАЙЛА' }));
      const input = el('input', { class: 'input', type: 'text', placeholder: 'Например: Расписание на май' }); field.appendChild(input); body.appendChild(field);
      setTimeout(() => input.focus(), 30); body._getValue = () => input.value.trim();
    },
    footerBuilder(footer) {
      footer.appendChild(el('button', { class: 'btn btn-ghost', text: 'ОТМЕНА', onclick: closeModal }));
      footer.appendChild(el('button', { class: 'btn btn-primary', text: 'СОЗДАТЬ', onclick: async () => {
        const name = $('modalBody')._getValue(); if (!name) { toast('Введите имя', 'error'); return; }
        try { const created = await api.createDataset(name); toast('Файл данных создан', 'success'); closeModal(); state.activeDatasetId = created.id; await loadDatasets(); await loadDatasetsTable(); await loadRoutes(); } catch (err) { toast(err.message, 'error'); }
      }}));
    }
  });
});

async function loadRoutes() {
  const body = $('routesBody'); body.innerHTML = ''; $('routesEmpty').hidden = true;
  if (!state.activeDatasetId) { $('routesEmpty').hidden = false; $('routesEmpty').textContent = 'НЕТ АКТИВНОГО ФАЙЛА ДАННЫХ'; return; }
  const params = { dataset: state.activeDatasetId, search: state.search, searchField: state.searchField, sort: state.sortField, order: state.sortOrder };
  let list; try { list = await api.listRoutes(params); } catch (err) { toast(err.message, 'error'); return; }
  if (list.length === 0) { $('routesEmpty').hidden = false; $('routesEmpty').textContent = state.search ? 'НИЧЕГО НЕ НАЙДЕНО' : 'РЕЙСОВ ПОКА НЕТ'; return; }
  list.forEach(r => body.appendChild(buildRouteRow(r))); updateSortIndicators();
}

function buildRouteRow(r) {
  const tr = document.createElement('tr');
  tr.appendChild(el('td', { text: r.routeNumber })); tr.appendChild(el('td', { text: r.busType })); tr.appendChild(el('td', { text: r.destination }));
  tr.appendChild(el('td', { text: formatDateTime(r.departureTime) })); tr.appendChild(el('td', { text: formatDateTime(r.arrivalTime) }));
  const actions = el('div', { class: 'row-actions' });
  actions.appendChild(el('button', { class: 'btn btn-ghost btn-sm', text: 'ИЗМ.', onclick: () => openRouteDialog(r) }));
  actions.appendChild(el('button', { class: 'btn btn-danger btn-sm', text: '×', onclick: () => deleteRoute(r) }));
  const td = document.createElement('td'); td.className = 'actions-col admin-only'; if (!state.user || state.user.role !== 1) td.hidden = true; td.appendChild(actions); tr.appendChild(td);
  return tr;
}

$('searchInput').addEventListener('input', (e) => { state.search = e.target.value.trim(); clearTimeout(window._searchTimer); window._searchTimer = setTimeout(loadRoutes, 250); });
$('searchField').addEventListener('change', (e) => { state.searchField = e.target.value; loadRoutes(); });
document.querySelectorAll('#routesTable th.sortable').forEach(th => {
  th.addEventListener('click', () => {
    const field = th.dataset.sort;
    if (state.sortField === field) state.sortOrder = state.sortOrder === 'ASC' ? 'DESC' : 'ASC';
    else { state.sortField = field; state.sortOrder = 'ASC'; }
    loadRoutes();
  });
});
function updateSortIndicators() {
  document.querySelectorAll('#routesTable th.sortable').forEach(th => {
    th.classList.remove('sorted-asc', 'sorted-desc');
    if (th.dataset.sort === state.sortField) th.classList.add(state.sortOrder === 'ASC' ? 'sorted-asc' : 'sorted-desc');
  });
}

function openRouteDialog(route = null) {
  if (!state.activeDatasetId) { toast('Сначала выберите файл данных', 'error'); return; }
  const isEdit = route !== null; const now = Date.now();
  const defDep = isEdit ? route.departureTime : now + 60 * 60 * 1000; const defArr = isEdit ? route.arrivalTime : defDep + 2 * 60 * 60 * 1000;
  openModal({
    title: isEdit ? `РЕДАКТИРОВАНИЕ РЕЙСА #${route.id}` : 'НОВЫЙ РЕЙС',
    bodyBuilder(body) {
      const fNumber = el('label', { class: 'field' }); fNumber.appendChild(el('span', { text: 'НОМЕР РЕЙСА' })); const iNumber = el('input', { class: 'input', type: 'text', value: isEdit ? route.routeNumber : '' }); fNumber.appendChild(iNumber);
      const fType = el('label', { class: 'field' }); fType.appendChild(el('span', { text: 'ТИП АВТОБУСА' })); const iType = el('input', { class: 'input', type: 'text', placeholder: 'Автобус / Микроавтобус', value: isEdit ? route.busType : '' }); fType.appendChild(iType);
      const fDest = el('label', { class: 'field' }); fDest.appendChild(el('span', { text: 'ПУНКТ НАЗНАЧЕНИЯ' })); const iDest = el('input', { class: 'input', type: 'text', value: isEdit ? route.destination : '' }); fDest.appendChild(iDest);
      const row = el('div', { class: 'field-row' });
      const fDep = el('label', { class: 'field' }); fDep.appendChild(el('span', { text: 'ОТПРАВЛЕНИЕ' })); const iDep = el('input', { class: 'input', type: 'datetime-local', value: toDateTimeLocal(defDep) }); fDep.appendChild(iDep);
      const fArr = el('label', { class: 'field' }); fArr.appendChild(el('span', { text: 'ПРИБЫТИЕ' })); const iArr = el('input', { class: 'input', type: 'datetime-local', value: toDateTimeLocal(defArr) }); fArr.appendChild(iArr);
      row.appendChild(fDep); row.appendChild(fArr); body.appendChild(fNumber); body.appendChild(fType); body.appendChild(fDest); body.appendChild(row);
      setTimeout(() => iNumber.focus(), 30);
      body._getValue = () => ({ datasetId: state.activeDatasetId, routeNumber: iNumber.value.trim(), busType: iType.value.trim(), destination: iDest.value.trim(), departureTime: fromDateTimeLocal(iDep.value), arrivalTime: fromDateTimeLocal(iArr.value) });
    },
    footerBuilder(footer) {
      footer.appendChild(el('button', { class: 'btn btn-ghost', text: 'ОТМЕНА', onclick: closeModal }));
      footer.appendChild(el('button', { class: 'btn btn-primary', text: isEdit ? 'СОХРАНИТЬ' : 'ДОБАВИТЬ', onclick: async () => {
        const data = $('modalBody')._getValue();
        try { if (isEdit) { await api.updateRoute(route.id, data); toast('Рейс обновлён', 'success'); } else { await api.createRoute(data); toast('Рейс добавлен', 'success'); } closeModal(); await loadRoutes(); } catch (err) { toast(err.message, 'error'); }
      }}));
    }
  });
}

async function deleteRoute(route) {
  const ok = await confirmDialog('УДАЛЕНИЕ РЕЙСА', `Вы действительно хотите удалить рейс №${route.routeNumber} (${route.destination})?`);
  if (!ok) return; try { await api.deleteRoute(route.id); toast('Рейс удалён', 'success'); await loadRoutes(); } catch (err) { toast(err.message, 'error'); }
}
$('addRouteBtn').addEventListener('click', () => openRouteDialog(null));

$('filterTaskBtn').addEventListener('click', () => {
  if (!state.activeDatasetId) { toast('Сначала выберите файл данных', 'error'); return; }
  openModal({
    title: 'ИНДИВИДУАЛЬНАЯ ЗАДАЧА',
    bodyBuilder(body) {
      body.appendChild(el('p', { text: 'Найти все рейсы, прибывающие не позднее, чем за 12 часов до заданного времени.', style: 'margin:0;font-size:13px;' }));
      const fTime = el('label', { class: 'field' }); fTime.appendChild(el('span', { text: 'ЦЕЛЕВОЕ ВРЕМЯ ПРИБЫТИЯ' })); const iTime = el('input', { class: 'input', type: 'datetime-local', value: toDateTimeLocal(Date.now() + 24 * 60 * 60 * 1000) }); fTime.appendChild(iTime);
      const fDest = el('label', { class: 'field' }); fDest.appendChild(el('span', { text: 'ПУНКТ НАЗНАЧЕНИЯ (необязательно)' })); const iDest = el('input', { class: 'input', type: 'text', placeholder: 'Оставьте пустым — любой пункт' }); fDest.appendChild(iDest);
      body.appendChild(fTime); body.appendChild(fDest);
      const result = el('div', { id: 'filterResult', hidden: '' }); body.appendChild(result);
      body._getValue = () => ({ datasetId: state.activeDatasetId, targetTime: fromDateTimeLocal(iTime.value), destination: iDest.value.trim() });
    },
    footerBuilder(footer) {
      footer.appendChild(el('button', { class: 'btn btn-ghost', text: 'ЗАКРЫТЬ', onclick: closeModal }));
      footer.appendChild(el('button', { class: 'btn btn-accent', text: 'НАЙТИ', onclick: async () => {
        const data = $('modalBody')._getValue(); if (!data.targetTime) { toast('Укажите целевое время', 'error'); return; }
        try { const res = await api.filterRoutes(data); renderFilterResult(res); } catch (err) { toast(err.message, 'error'); }
      }}));
    }
  });
});

function renderFilterResult(res) {
  const box = $('filterResult'); box.innerHTML = ''; box.hidden = false; box.className = 'filter-result';
  box.appendChild(el('p', { class: 'filter-summary', html: `ЦЕЛЕВОЕ ВРЕМЯ: <b>${formatDateTime(res.targetTime)}</b><br>ПОРОГ (T − 12ч): <b>${formatDateTime(res.threshold)}</b><br>НАЙДЕНО РЕЙСОВ: <b>${res.routes.length}</b>` }));
  if (res.routes.length === 0) { box.appendChild(el('p', { text: 'НИ ОДИН РЕЙС НЕ ПОДХОДИТ', style: 'margin:10px 0 0;font-weight:700;' })); return; }
  const list = el('div', { style: 'display:flex;flex-direction:column;gap:8px;' });
  res.routes.forEach(r => {
    const item = el('div', { style: 'background:#fff;border:2px solid #000;padding:8px 10px;font-size:12px;' });
    item.innerHTML = `<b>№${r.routeNumber}</b> · ${r.busType} · ${r.destination}<br>ОТПРАВЛЕНИЕ: ${formatDateTime(r.departureTime)}<br>ПРИБЫТИЕ:&nbsp;&nbsp;&nbsp;&nbsp;${formatDateTime(r.arrivalTime)}`;
    list.appendChild(item);
  });
  box.appendChild(list);
}

async function loadUsers() {
  const body = $('usersBody'); body.innerHTML = ''; $('usersEmpty').hidden = true;
  let list; try { list = await api.listUsers(); } catch (err) { toast(err.message, 'error'); return; }
  if (list.length === 0) { $('usersEmpty').hidden = false; return; }
  list.forEach(u => {
    const tr = document.createElement('tr');
    tr.appendChild(el('td', { text: u.id })); tr.appendChild(el('td', { text: u.login })); tr.appendChild(el('td', { text: u.role === 1 ? 'АДМИН' : 'ПОЛЬЗОВАТЕЛЬ' }));
    const actions = el('div', { class: 'row-actions' });
    actions.appendChild(el('button', { class: 'btn btn-ghost btn-sm', text: 'ИЗМ.', onclick: () => openUserDialog(u) }));
    actions.appendChild(el('button', { class: 'btn btn-danger btn-sm', text: '×', onclick: () => deleteUser(u) }));
    const td = document.createElement('td'); td.className = 'actions-col'; td.appendChild(actions); tr.appendChild(td); body.appendChild(tr);
  });
}

function openUserDialog(user = null) {
  const isEdit = user !== null;
  openModal({
    title: isEdit ? `ПОЛЬЗОВАТЕЛЬ #${user.id}` : 'НОВЫЙ ПОЛЬЗОВАТЕЛЬ',
    bodyBuilder(body) {
      const fLogin = el('label', { class: 'field' }); fLogin.appendChild(el('span', { text: 'ЛОГИН' })); const iLogin = el('input', { class: 'input', type: 'text', value: isEdit ? user.login : '' }); fLogin.appendChild(iLogin);
      const fPass = el('label', { class: 'field' }); fPass.appendChild(el('span', { text: isEdit ? 'НОВЫЙ ПАРОЛЬ (пусто — не менять)' : 'ПАРОЛЬ' })); const iPass = el('input', { class: 'input', type: 'password', autocomplete: 'new-password' }); fPass.appendChild(iPass);
      const fRole = el('label', { class: 'field' }); fRole.appendChild(el('span', { text: 'РОЛЬ' })); const sRole = el('select', { class: 'select' }); sRole.appendChild(el('option', { value: '0', text: 'ПОЛЬЗОВАТЕЛЬ' })); sRole.appendChild(el('option', { value: '1', text: 'АДМИНИСТРАТОР' })); sRole.value = String(isEdit ? user.role : 0); fRole.appendChild(sRole);
      body.appendChild(fLogin); body.appendChild(fPass); body.appendChild(fRole);
      setTimeout(() => iLogin.focus(), 30);
      body._getValue = () => ({ login: iLogin.value.trim(), password: iPass.value, role: Number(sRole.value) });
    },
    footerBuilder(footer) {
      footer.appendChild(el('button', { class: 'btn btn-ghost', text: 'ОТМЕНА', onclick: closeModal }));
      footer.appendChild(el('button', { class: 'btn btn-primary', text: isEdit ? 'СОХРАНИТЬ' : 'СОЗДАТЬ', onclick: async () => {
        const data = $('modalBody')._getValue();
        try { if (isEdit) { await api.updateUser(user.id, data); toast('Пользователь обновлён', 'success'); } else { await api.createUser(data); toast('Пользователь создан', 'success'); } closeModal(); await loadUsers(); } catch (err) { toast(err.message, 'error'); }
      }}));
    }
  });
}

async function deleteUser(user) {
  const ok = await confirmDialog('УДАЛЕНИЕ ПОЛЬЗОВАТЕЛЯ', `Вы действительно хотите удалить пользователя «${user.login}»?`);
  if (!ok) return; try { await api.deleteUser(user.id); toast('Пользователь удалён', 'success'); await loadUsers(); } catch (err) { toast(err.message, 'error'); }
}
$('addUserBtn').addEventListener('click', () => openUserDialog(null));

(async function init() {
  if (!getToken()) { showLogin(); return; }
  try { state.user = await api.me(); await enterApp(); } catch { setToken(''); showLogin(); }
})();