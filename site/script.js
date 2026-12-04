document.addEventListener('DOMContentLoaded', () => {
  const burger = document.querySelector('.navbar-burger');
  const menu = document.querySelector('.links');
  const header = document.querySelector('header');
  let topo = document.querySelector('.voltar-topo');

  // Menu burger
  if (burger && menu) {
    document.querySelector('.burger-container')?.addEventListener('click', () => {
      burger.classList.toggle('is-active');
      menu.classList.toggle('is-active');
    });

    document.querySelectorAll('.links a').forEach(a => {
      a.addEventListener('click', () => {
        burger.classList.remove('is-active');
        menu.classList.remove('is-active');
      });
    });
  }

  // Animação com IntersectionObserver
  const elementos = document.querySelectorAll('section, .card, .hero-text, h2, section p');
  const observer = new IntersectionObserver(entries => {
    entries.forEach(entry => {
      if (entry.isIntersecting) entry.target.classList.add('aparecer');
    });
  }, { threshold: 0.15 });

  elementos.forEach(el => {
    el.classList.add('animar');
    observer.observe(el);
  });

  // Scroll suave para âncoras
  document.querySelectorAll('a[href^="#"]').forEach(a => {
    a.addEventListener('click', e => {
      const destino = document.querySelector(a.getAttribute('href'));
      if (destino) {
        e.preventDefault();
        destino.scrollIntoView({ behavior: 'smooth' });
      }
    });
  });

  // Botão voltar ao topo
  if (!topo) {
    topo = document.createElement('button');
    topo.textContent = '↑';
    topo.className = 'voltar-topo';
    document.body.appendChild(topo);
  }

  window.addEventListener('scroll', () => {
    header?.classList.toggle('header-scrolled', window.scrollY > 50);
    topo.classList.toggle('mostrar', window.scrollY > 400);
  });

  topo.addEventListener('click', () => {
    window.scrollTo({ top: 0, behavior: 'smooth' });
  });

  // Efeito hover nos cards
  document.querySelectorAll('.card').forEach(card => {
    card.addEventListener('mouseenter', () => card.classList.add('card-hover'));
    card.addEventListener('mouseleave', () => card.classList.remove('card-hover'));
  });
});

// Função para revelar imagens ao rolar
function revealOnScroll() {
  const images = document.querySelectorAll("img");
  const windowHeight = window.innerHeight;

  images.forEach(img => {
    const position = img.getBoundingClientRect().top;
    if (position < windowHeight - 100) {
      img.classList.add("show");
    }
  });
}

window.addEventListener("scroll", revealOnScroll);
window.addEventListener("load", revealOnScroll);
