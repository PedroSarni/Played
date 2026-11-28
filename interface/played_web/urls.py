from django.urls import path
from catalogo.views import index

urlpatterns = [path("", index, name="index")]
