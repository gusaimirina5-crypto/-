const API_BASE = '/api';
const TOKEN_KEY = 'bus_schedule_token';
let token = localStorage.getItem(TOKEN_KEY) || '';

export function setToken(t) {
  token = t || '';
  if (token) localStorage.setItem(TOKEN_KEY, token);
  else       localStorage.removeItem(TOKEN_KEY);
}

export function getToken() { return token; }

async function request(method, path, body) {
  const headers = {};
  if (token) headers['Authorization'] = 'Bearer ' + token;
  if (body !== undefined) headers['Content-Type'] = 'application/json';

  let res;
  try {
    res = await fetch(API_BASE + path, { method, headers, body: body !== undefined ? JSON.stringify(body) : undefined });
  } catch (e) { throw new Error('Сервер недоступен'); }

  let data = null;
  const text = await res.text();
  if (text) { try { data = JSON.parse(text); } catch { data = text; } }

  if (!res.ok) {
    const msg = (data && data.error) ? data.error : `Ошибка ${res.status}`;
    const err = new Error(msg); err.status = res.status; throw err;
  }
  return data;
}

export const api = {
  login:         (login, password) => request('POST', '/auth/login', { login, password }),
  logout:        ()                => request('POST', '/auth/logout'),
  me:            ()                => request('GET',  '/auth/me'),
  
  listUsers:     ()                => request('GET',    '/users'),
  createUser:    (data)            => request('POST',   '/users', data),
  updateUser:    (id, data)        => request('PATCH',  `/users/${id}`, data),
  deleteUser:    (id)              => request('DELETE', `/users/${id}`),
  
  listDatasets:  ()                => request('GET',    '/datasets'),
  createDataset: (name)            => request('POST',   '/datasets', { name }),
  deleteDataset: (id)              => request('DELETE', `/datasets/${id}`),
  countRoutes:   (id)              => request('GET',    `/datasets/${id}/route-count`),
  
  listRoutes:    (params)          => request('GET',    '/routes?' + new URLSearchParams(params)),
  createRoute:   (data)            => request('POST',   '/routes', data),
  updateRoute:   (id, data)        => request('PATCH',  `/routes/${id}`, data),
  deleteRoute:   (id)              => request('DELETE', `/routes/${id}`),
  filterRoutes:  (data)            => request('POST',   '/routes/filter', data)
};