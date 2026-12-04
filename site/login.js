document.addEventListener("DOMContentLoaded", function() {
    var loginTab = document.getElementById("loginTab");
    var registerTab = document.getElementById("registerTab");
    var loginForm = document.getElementById("loginForm");
    var registerForm = document.getElementById("registerForm");

    // Alternar para aba de Login
    loginTab.onclick = function() {
        loginTab.classList.add("active");
        registerTab.classList.remove("active");
        loginForm.classList.remove("hidden");
        registerForm.classList.add("hidden");
    };

    // Alternar para aba de Cadastro
    registerTab.onclick = function() {
        registerTab.classList.add("active");
        loginTab.classList.remove("active");
        loginForm.classList.add("hidden");
        registerForm.classList.remove("hidden");
    };

    // Lógica de Login
    loginForm.onsubmit = function(e) {
        e.preventDefault();
        var msg = document.getElementById("loginMessage");
        var dados = new FormData(loginForm);

        msg.textContent = "Aguarde...";
        msg.style.color = "white";

        fetch("conexao.php", {
            method: "POST",
            body: dados
        })
        .then(function(res) { return res.json(); })
        .then(function(data) {
            msg.textContent = data.mensagem;
            msg.style.color = (data.status === "sucesso") ? "green" : "red";
            if (data.status === "sucesso") {
                setTimeout(function() {
                    window.location.href = "index2.html"; // <--- CORRIGIDO AQUI
                }, 2000);
            }
        })
        .catch(function(err) {
            msg.textContent = "Erro de conexão com o servidor";
            msg.style.color = "red";
        });
    };

    // Lógica de Cadastro
    registerForm.onsubmit = function(e) {
        e.preventDefault();
        var msg = document.getElementById("registerMessage");
        var dados = new FormData(registerForm);

        msg.textContent = "Aguardando...";
        msg.style.color = "white";

        fetch("conexao.php", {
            method: "POST",
            body: dados
        })
        .then(function(res) { return res.json(); })
        .then(function(data) {
            msg.textContent = data.mensagem;
            msg.style.color = (data.status === "sucesso") ? "green" : "red";

            if (data.status === "sucesso") {
                registerForm.reset();
                setTimeout(function() {
                    loginTab.click();
                }, 3000);
            }
        })
        .catch(function(err) {
            msg.textContent = "Erro de conexão com o servidor";
            msg.style.color = "red";
        });
    };

    // Mostrar/Ocultar Senha
    var btnSenhas = document.querySelectorAll(".show-password");
    for (var i = 0; i < btnSenhas.length; i++) {
        btnSenhas[i].onclick = function() {
            var targetId = this.getAttribute("data-target");
            var campo = document.getElementById(targetId);
            if (campo.type === "password") {
                campo.type = "text";
                this.textContent = "Ocultar";
            } else {
                campo.type = "password";
                this.textContent = "Mostrar";
            }
        };
    }
});